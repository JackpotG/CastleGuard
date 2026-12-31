#include "Oath/OathBattle.h"
#include "Battle/MonsterGuard.h"
#include <cmath>
#include <algorithm>
using ax::Vec2;

namespace oath
{
namespace
{
constexpr float TAU = 6.283185307f;
float direction(Vec2 v) { return std::atan2(v.y, v.x); }
float deltaAngle(float target, float current) { return std::remainder(target - current, TAU); }
float rank(const Contact& c, Policy priority, const std::vector<Contact>& contacts, const MachineTuning& t)
{
    const float preferred = t.preferredBonus;
    float score = c.distance;
    switch (priority)
    {
    case Policy::Fast:
        // 快速怪贴墙攻击时速度为零，仍是优先目标。同类先打临墙者，其他敌人沿用移速权重。
        score -= c.type == MonsterType::Fast ? preferred : c.target.velocity.length() * t.speedWeight;
        break;
    case Policy::Ranged: if (c.type == MonsterType::Ranged || c.type == MonsterType::Flyer) score -= preferred; break;
    case Policy::Healer: if (c.type == MonsterType::Healer) score -= preferred; break;
    case Policy::Weak: score = c.hp; break;
    case Policy::Bomber: if (c.type == MonsterType::Bomber) score -= preferred; break;
    case Policy::AvoidShield: if (c.target.blocksArrows) score += t.shieldPenalty; break;
    case Policy::Crowd:
        for (const auto& other : contacts)
            if ((c.target.center - other.target.center).lengthSquared() < t.crowdRadius * t.crowdRadius)
                score -= t.crowdBonus;
        break;
    default: break;
    }
    return score;
}
}

float Drive::interval(const Machine& m, float normal) const
{
    const auto& t = m.tuning;
    const float transmission = m.efficiency(Winch) * .01f;
    return normal * std::max(t.reloadMin, t.reloadBase - t.reloadGain * m.power(Winch)) / std::max(.2f, transmission);
}

Aim Drive::advance(float dt, const Machine& m, Policy policy, const std::vector<Contact>& contacts,
                   Vec2 origin, float scale, float speed, float reload, bool strained)
{
    if (!m.tier || dt <= 0) return {};
    const auto& t = m.tuning;
    _hold -= dt;
    _scan -= dt;
    const Contact* chosen = nullptr;
    float best = 0;
    for (const auto& c : contacts)
    {
        if (c.id == _lock && _hold > 0 && m.functional(Tracker)) { chosen = &c; break; }
        const float score = rank(c, policy, contacts, t) + (c.claimed && m.functional(Command) ? t.claimedPenalty : 0);
        if (!chosen || score < best) { chosen = &c; best = score; }
    }
    const float friction = m.efficiency(Brake) * .01f * (t.brakeBase + t.brakeGain * m.power(Brake));
    const float maxSpeed = m.efficiency(Ring) * .01f * (t.turnBase + t.turnGain * m.power(Ring)) * (strained ? t.strainedRatio : 1);
    const float accel = m.efficiency(Motor) * .01f * (t.accelBase + t.accelGain * m.power(Motor));
    if (!chosen)
    {
        _lock = 0;
        _speed -= std::clamp(_speed, -friction * dt, friction * dt);
        _angle += _speed * dt;
        return {origin + Vec2(std::cos(_angle), std::sin(_angle)) * 300};
    }
    if (chosen->id != _lock || _hold <= 0)
    {
        _lock = chosen->id;
        _hold = t.lockBase + t.lockGain * m.power(Tracker);
        _scan = 0;
    }
    const auto& target = chosen->target;
    Vec2 relative = target.center - origin;
    if (_scan <= 0)
    {
        _scan = 1 / ((t.scanBase + t.scanGain * m.power(Lens)) * m.efficiency(Lens) * .01f);
        _velocity = target.velocity;
    }
    if (m.functional(Computer) && m.functional(Range) && speed > 0)
    {
        const float turn = std::abs(deltaAngle(direction(relative), _angle)) / maxSpeed;
        const float wait = std::max(reload, turn);
        const float horizon = std::min(t.leadMax, t.leadBase + t.leadGain * m.power(Range));
        const float quality = std::min(1.f, t.qualityBase + t.qualityGain * m.power(Computer));
        relative = ArrowAim::intercept(relative, _velocity, target.travel, scale, speed, wait, horizon, quality);
    }
    const float error = deltaAngle(direction(relative), _angle);
    const float desired = std::copysign(std::min(maxSpeed, std::sqrt(2 * friction * std::abs(error))), error);
    const float step = (std::abs(desired) < std::abs(_speed) || desired * _speed < 0 ? friction : accel) * dt;
    _speed += std::clamp(desired - _speed, -step, step);
    _angle = std::remainder(_angle + _speed * dt, TAU);
    const float tolerance = std::min(t.aimTolerance, (target.radius + t.aimMargin) / std::max(1.f, relative.length()));
    const bool aligned = std::abs(deltaAngle(direction(relative), _angle)) <= tolerance &&
                         std::abs(_speed) < t.stableBase + t.stableGain * m.power(Stabilizer);
    return {origin + Vec2(std::cos(_angle), std::sin(_angle)) * 300, chosen->id, aligned && reload <= 0};
}

int Rite::advance(float dt, const Progress& p, int towers, int readySlot)
{
    _strain = std::max(0.f, _strain - dt);
    if (!p.rules.casting || !p.orders.cast || !p.machine.functional(Core) || !p.machine.functional(Command))
    {
        cancel();
        return -1;
    }
    if (_slot < 0)
    {
        if (readySlot < 0) return -1;
        const auto& t = p.rules.tuning;
        _sacrifice = p.rules.ritual == Ritual::Sacrifice || (p.rules.ritual == Ritual::Either && p.orders.sacrifice);
        if (_sacrifice ? _energy < t.energyCost : towers < 1) return -1;
        if (_sacrifice)
        {
            _energy -= t.energyCost;
            _strain = t.strainSeconds;
            _overloaded = true;
        }
        _remaining = (_sacrifice ? t.sacrificeSeconds : t.channelSeconds) / (1 + t.coreGain * p.machine.power(Core));
        _slot = readySlot;
        return -1;
    }
    _remaining -= dt;
    if (_remaining > 0) return -1;
    const int release = _slot;
    cancel();
    return release;
}

void Battle::coordinate(float delta, const Machine& m, MonsterInstanceId target)
{
    if (!automatic || !m.functional(Command)) return;
    commandDelay -= delta;
    if (commandDelay > 0) return;
    commanded = target;
    commandDelay = 1.f / (m.tuning.commandBase + m.tuning.commandGain * m.power(Command));
}

void Battle::begin(const Progress& progress, bool continueControl, float heading)
{
    // 亲征约束出征入口。入场后，重试与下一关都沿用上一场的执弓者。
    const bool mounted = continueControl ? automatic : progress.orders.autoBow;
    *this = {};
    if (progress.machine.tier && (mounted || progress.trip.active())) engage(heading);
}

void Battle::recordShot(int count)
{
    (automatic ? result.stats.machine : result.stats.player).shots += count;
}

void Battle::recordTarget(MonsterInstanceId target, const std::vector<Contact>& contacts)
{
    // 离弦时才算一轮。转向、待装填、同轮多重箭都不额外计数。
    if (!automatic || !target || contacts.size() < 2) return;
    bool fast = false, other = false;
    const Contact* chosen = nullptr;
    for (const auto& c : contacts)
    {
        if (c.id == target) chosen = &c;
        if (c.type == MonsterType::Fast) fast = true;
        else other = true;
    }
    if (!fast || !other || !chosen) return;
    ++result.stats.mixedVolleys;
    if (chosen->type == MonsterType::Fast) ++result.stats.atRunners;
}

void Battle::recordHit(CombatSource source)
{
    if (source == CombatSource::Player) ++result.stats.player.hits;
    if (source == CombatSource::Machine) ++result.stats.machine.hits;
}

void Battle::spawned(MonsterType type)
{
    result.seen.insert(type);
    if (type == MonsterType::Fast) ++result.stats.runners;
    if (MonsterGuard::kindOf(type) == MonsterGuard::Kind::Seal) ++result.stats.seals;
}

void Battle::reachedWall(MonsterType type, MonsterInstanceId id)
{
    // 击退后重新进入近战距离仍算同一只。复用怪物池的下一只会拿到新的出生 ID。
    if (type == MonsterType::Fast && _reached.insert(id).second) ++result.stats.reached;
}

void Battle::engage(float heading)
{
    drive.engage(heading);
    automatic = result.delegated = true;
}
bool Battle::takeOver(bool crisis)
{
    if (!automatic) return false;
    automatic = false;
    commanded = 0;
    commandDelay = 0;
    // 战报保留本场的危城降临。救援奖励还要求守军执弓时跌过警戒线。
    if (crisis) result.takeover = Takeover::Crisis;
    else if (result.takeover == Takeover::None) result.takeover = Takeover::Ordinary;
    result.rescued |= crisis && alarm;
    rite.cancel();
    return true;
}
}

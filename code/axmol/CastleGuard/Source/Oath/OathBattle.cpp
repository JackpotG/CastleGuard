#include "Oath/OathBattle.h"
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
float rank(const Contact& c, Policy priority, const std::vector<Contact>& contacts)
{
    float score = c.distance;
    switch (priority)
    {
    case Policy::Fast: score -= c.target.velocity.length() * 8; break;
    case Policy::Ranged: if (c.type == MonsterType::Ranged || c.type == MonsterType::Flyer) score -= 4000; break;
    case Policy::Healer: if (c.type == MonsterType::Healer) score -= 4000; break;
    case Policy::Weak: score = c.hp; break;
    case Policy::Bomber: if (c.type == MonsterType::Bomber) score -= 4000; break;
    case Policy::AvoidShield: if (c.target.blocksArrows) score += 4000; break;
    case Policy::Crowd:
        for (const auto& other : contacts)
            if ((c.target.center - other.target.center).lengthSquared() < 10000) score -= 1000;
        break;
    default: break;
    }
    return score;
}
}

float Drive::interval(const Machine& m, float normal) const
{
    const float transmission = m.efficiency(Winch) * .01f;
    return normal * std::max(.80f, 1.36f - .014f * m.power(Winch)) / std::max(.2f, transmission);
}

Aim Drive::advance(float dt, const Machine& m, Policy policy, const std::vector<Contact>& contacts,
                   Vec2 origin, float scale, float speed, float reload, bool strained)
{
    if (!m.tier || dt <= 0) return {};
    _hold -= dt;
    _scan -= dt;
    const Contact* chosen = nullptr;
    float best = 0;
    for (const auto& c : contacts)
    {
        if (c.id == _lock && _hold > 0 && m.functional(Tracker)) { chosen = &c; break; }
        const float score = rank(c, policy, contacts) + (c.claimed && m.functional(Command) ? 2000 : 0);
        if (!chosen || score < best) { chosen = &c; best = score; }
    }
    const float friction = m.efficiency(Brake) * .01f * (5 + .5f * m.power(Brake));
    const float maxSpeed = m.efficiency(Ring) * .01f * (1.5f + .13f * m.power(Ring)) * (strained ? .55f : 1);
    const float accel = m.efficiency(Motor) * .01f * (3 + .56f * m.power(Motor));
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
        _hold = .35f + .02f * m.power(Tracker);
        _scan = 0;
    }
    const auto& target = chosen->target;
    Vec2 relative = target.center - origin;
    if (_scan <= 0)
    {
        _scan = 1 / ((3 + m.power(Lens)) * m.efficiency(Lens) * .01f);
        _velocity = target.velocity;
    }
    if (m.functional(Computer) && m.functional(Range) && speed > 0)
    {
        const float turn = std::abs(deltaAngle(direction(relative), _angle)) / maxSpeed;
        const float wait = std::max(reload, turn);
        const float horizon = std::min(2.5f, .45f + .05f * m.power(Range));
        const float quality = std::min(1.f, .68f + .016f * m.power(Computer));
        relative = ArrowAim::intercept(relative, _velocity, target.travel, scale, speed, wait, horizon, quality);
    }
    const float error = deltaAngle(direction(relative), _angle);
    const float desired = std::copysign(std::min(maxSpeed, std::sqrt(2 * friction * std::abs(error))), error);
    const float step = (std::abs(desired) < std::abs(_speed) || desired * _speed < 0 ? friction : accel) * dt;
    _speed += std::clamp(desired - _speed, -step, step);
    _angle = std::remainder(_angle + _speed * dt, TAU);
    const float tolerance = std::min(.055f, (target.radius + 3) / std::max(1.f, relative.length()));
    const bool aligned = std::abs(deltaAngle(direction(relative), _angle)) <= tolerance &&
                         std::abs(_speed) < .7f + .06f * m.power(Stabilizer);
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
        _sacrifice = p.rules.ritual == Ritual::Sacrifice || (p.rules.ritual == Ritual::Either && p.orders.sacrifice);
        if (_sacrifice ? _energy < 3 : towers < 1) return -1;
        if (_sacrifice)
        {
            _energy -= 3;
            _strain = 3;
            _overloaded = true;
        }
        _remaining = (_sacrifice ? .7f : 2.1f) / (1 + .012f * p.machine.power(Core));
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
    commandDelay = 1.f / (1.f + .25f * m.power(Command));
}

void Battle::begin(Attendance reason, const Progress& progress, bool continueControl, float heading)
{
    // 重试和直接进入下一普通关沿用上场操弓者。强制亲征不覆盖钟楼的普通关指令。
    const bool mounted = continueControl && canDelegate() ? automatic : progress.orders.autoBow;
    *this = {};
    require(reason);
    if (progress.machine.tier && (mounted || progress.trip.active())) engage(heading);
}

void Battle::engage(float heading)
{
    if (!canDelegate()) return;
    drive.engage(heading);
    automatic = result.delegated = true;
}
bool Battle::takeOver(bool crisis)
{
    if (!automatic) return false;
    automatic = false;
    commanded = 0;
    commandDelay = 0;
    result.rescued |= crisis && alarm;
    rite.cancel();
    return true;
}
}

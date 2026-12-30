// 怪物在攻击范围内的移动与出手。时序归 MonsterAttack，部件动画归 MonsterView。
#include "Scene/MainScene.h"
#include "UI/MonsterView.h"

#include <algorithm>
#include <cmath>

using namespace ax;

namespace
{
constexpr float HEALER_RADIUS = 110.f;
constexpr float FLYER_SWAY_AMP = 55.f;
constexpr float FLYER_SWAY_FREQ = 4.f;
}  // namespace

void MainScene::advanceAirborne(Monster& m, float delta, float moveScale)
{
    if (m.reach.limit <= 0) return;
    const bool heavy = m.attack.action() == MonsterAction::CrownVolley;
    const Vec2 pos = m.node->getPosition();
    // 短射程也能换航点。先把目的地收进可活动的空域，再限制横摆造成的越界。
    const auto within = [&](const Vec2& point, float radius) {
        const Vec2 offset = point - m.targetPos;
        if (offset.lengthSquared() <= radius * radius) return point;
        return m.targetPos + offset.getNormalized() * radius;
    };
    const float roam = m.reach.limit * .95f;
    Vec2 dir = within(m.wanderTarget, roam) - pos;
    if (dir.length() < std::min(heavy ? 20.f : 14.f, roam * .2f))
    {
        m.wanderTarget = pickFlyerWaypoint();
        dir = within(m.wanderTarget, roam) - pos;
    }
    if (dir.lengthSquared() <= 1.f) return;
    dir.normalize();
    m.wanderPhase += FLYER_SWAY_FREQ * (heavy ? .6f : 1.f) * delta;
    const float swing = std::sin(m.wanderPhase) * FLYER_SWAY_AMP * (heavy ? .7f : 1.f);
    const Vec2 velocity = dir * (m.speed * movementScale(m)) + Vec2(-dir.y, dir.x) * swing;
    const Vec2 next = pos + velocity * moveScale * delta;
    m.node->setPosition(within({next.x, std::max(m.targetPos.y, next.y)}, m.reach.limit));
}

void MainScene::resolveWallStrike(const WallStrike& impact)
{
    if (_wallHP <= 0) return;
    if (wallCombatVisible())
        _wallImpacts.strike(impact.target, impact.action);
    damageWall(impact.damage, impact.source, DamageKind::Attack, impact.target.x);
}

void MainScene::releaseMonsterAction(Monster& m)
{
    const Vec2 origin = m.node->getPosition();
    const Vec2 center = origin + Vec2(0, m.bodyR);
#if CG_DEBUG_TOOLS
    if (m.attack.cue().strikes == 1)
        AXLOGD("[MonsterAttack] release type={} distance={:.2f} limit={} power={}",
               monsterTypeId(m.type), (origin - m.targetPos).length(), m.reach.limit, m.actionPower);
#endif
    if (auto cue = sound::attack(m.attack.action())) _audio.battle(*cue);
    switch (m.attack.action())
    {
    case MonsterAction::CrownVolley:
        _oath.boss.volley(m.instanceId);
        if (m.attack.cue().strikes == 1 && _mode->mode == GameMode::Campaign)
            AXLOGI("[BossBattle] volley released stage={} id={} projectiles={}",
                   _levelIndex + 1, m.instanceId, MonsterAttack::fanCount);
        for (int i = 0; i < MonsterAttack::fanCount; ++i)
            _enemyBolts.fire(center, {m.targetPos + Vec2(MonsterAttack::fanOffset(i), 0),
                                      attackPower(m), m.instanceId, m.attack.action()});
        break;
    case MonsterAction::Shoot:
    case MonsterAction::WingBolt:
        _enemyBolts.fire(center, {m.targetPos, attackPower(m), m.instanceId, m.attack.action()});
        break;
    case MonsterAction::Heal:
        for (auto& ally : _monsterPool)
        {
            if (!ally.active || ally.state == MonsterState::Dead || &ally == &m) continue;
            if ((ally.node->getPosition() - origin).lengthSquared() < HEALER_RADIUS * HEALER_RADIUS)
                ally.hp = std::min(ally.maxHp, ally.hp + m.actionPower);
        }
        _effects.spawn(4, center, HEALER_RADIUS, .5f);
        break;
    case MonsterAction::Summon:
    {
        const Vec2 at = origin + Vec2(20.f, 10.f);
        for (int i = 0; i < m.actionPower; ++i)
            spawnMinion(MonsterType::Normal, at + Vec2(8.f * i, 0.f));
        _effects.spawn(0, at, 30.f, .25f);
        break;
    }
    case MonsterAction::None:
    case MonsterAction::Detonate:  // 触城时单独结算，不能再补一击
        break;
    default:
        resolveWallStrike({m.targetPos, attackPower(m), m.instanceId, m.attack.action()});
        break;
    }
}

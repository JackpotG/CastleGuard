#include "Battle/EnemyBoltPool.h"

#include "Battle/MonsterParts.h"

#include <cmath>

using namespace ax;

namespace
{
constexpr int POOL_SIZE = 16;
constexpr float SPEED = 350.0f;
constexpr float HIT_RADIUS = 12.0f;
}

void EnemyBoltPool::init(Node* battleRoot)
{
    _bolts.reserve(POOL_SIZE);
    for (int i = 0; i < POOL_SIZE; ++i)
    {
        Bolt bolt;
        bolt.node = IconView::create();
        bolt.node->setVisible(false);
        battleRoot->addChild(bolt.node, 2);
        _bolts.push_back(bolt);
    }
}

void EnemyBoltPool::fire(const Vec2& from, const WallStrike& impact)
{
    for (auto& bolt : _bolts)
    {
        if (bolt.active) continue;
        const Vec2 direction = impact.target - from;
        if (direction.lengthSquared() < 1.0f) return;
        bolt.active = true;
        bolt.velocity = direction.getNormalized() * SPEED;
        bolt.impact = impact;
        const bool arrow = impact.action == MonsterAction::Shoot;
        const float angle = std::atan2(-direction.y, direction.x) * 57.29578f;
        bolt.node->show(arrow ? monster_parts::shaft : monster_parts::orb);
        bolt.node->setRotation(arrow ? angle : angle - 90);
        bolt.node->setScale(arrow ? .46f : impact.action == MonsterAction::CrownVolley ? .74f : .48f);
        bolt.node->setPosition(from);
        bolt.node->setVisible(true);
        return;
    }
    AXLOGD("[DamageReflection][EnemyBolt] pool full; shot dropped");
}

void EnemyBoltPool::update(float delta, const std::function<void(const WallStrike&)>& onHit)
{
    for (auto& bolt : _bolts)
    {
        if (!bolt.active) continue;
        const Vec2 position = bolt.node->getPosition() + bolt.velocity * delta;
        const Vec2 remaining = bolt.impact.target - position;
        // 卡顿时有可能一帧飞过整个接触圈。越过终点也按同一次命中结算。
        if (remaining.lengthSquared() < HIT_RADIUS * HIT_RADIUS || remaining.dot(bolt.velocity) <= 0)
        {
            onHit(bolt.impact);
            bolt.active = false;
            bolt.node->setVisible(false);
            continue;
        }
        bolt.node->setPosition(position);
    }
}

void EnemyBoltPool::clear()
{
    for (auto& bolt : _bolts)
    {
        bolt.active = false;
        bolt.node->setVisible(false);
    }
}

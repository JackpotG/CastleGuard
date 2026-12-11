#include "Battle/EnemyBoltPool.h"

#include "Battle/BattleFrames.h"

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
        bolt.node->show(BattleFrames::ENEMY_BOLT);
        bolt.node->setVisible(false);
        battleRoot->addChild(bolt.node, 2);
        _bolts.push_back(bolt);
    }
}

void EnemyBoltPool::fire(const Vec2& from, const Vec2& target, int damage, MonsterInstanceId source)
{
    for (auto& bolt : _bolts)
    {
        if (bolt.active) continue;
        const Vec2 direction = target - from;
        if (direction.lengthSquared() < 1.0f) return;
        bolt.active = true;
        bolt.velocity = direction.getNormalized() * SPEED;
        bolt.targetPos = target;
        bolt.damage = damage;
        bolt.source = source;
        bolt.node->setPosition(from);
        bolt.node->setVisible(true);
        return;
    }
    AXLOGD("[DamageReflection][EnemyBolt] pool full; shot dropped");
}

void EnemyBoltPool::update(float delta, const std::function<void(int, MonsterInstanceId)>& onHit)
{
    for (auto& bolt : _bolts)
    {
        if (!bolt.active) continue;
        const Vec2 position = bolt.node->getPosition() + bolt.velocity * delta;
        if ((position - bolt.targetPos).lengthSquared() < HIT_RADIUS * HIT_RADIUS)
        {
            onHit(bolt.damage, bolt.source);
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

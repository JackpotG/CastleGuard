#include "Battle/FireballPool.h"

using namespace ax;

namespace
{
constexpr int POOL_SIZE = 4;
constexpr float FLIGHT_TIME = 0.6f;
constexpr float ARC_HEIGHT = 120.0f;
}

void FireballPool::init(Node* battleRoot)
{
    _pool.reserve(POOL_SIZE);
    for (int i = 0; i < POOL_SIZE; ++i)
    {
        Fireball fireball;
        fireball.node = DrawNode::create();
        fireball.node->drawSolidCircle(Vec2::ZERO, 11.0f, 0.0f, 14, Color4F(0.95f, 0.40f, 0.08f, 1.0f));
        fireball.node->drawSolidCircle(Vec2::ZERO, 5.0f, 0.0f, 10, Color4F(1.0f, 0.88f, 0.40f, 1.0f));
        fireball.node->setVisible(false);
        battleRoot->addChild(fireball.node, 4);
        _pool.push_back(fireball);
    }
}

bool FireballPool::launch(const Vec2& from, const Vec2& target)
{
    for (auto& fireball : _pool)
    {
        if (fireball.active) continue;
        fireball.active = true;
        fireball.from = from;
        fireball.target = target;
        fireball.progress = 0.0f;
        fireball.node->setPosition(from);
        fireball.node->setVisible(true);
        return true;
    }
    return false;
}

void FireballPool::update(float delta, const std::function<void(const Vec2&)>& onImpact)
{
    for (auto& fireball : _pool)
    {
        if (!fireball.active) continue;
        fireball.progress += delta / FLIGHT_TIME;
        if (fireball.progress >= 1.0f)
        {
            onImpact(fireball.target);
            fireball.active = false;
            fireball.node->setVisible(false);
            continue;
        }
        const float arc = ARC_HEIGHT * 4.0f * fireball.progress * (1.0f - fireball.progress);
        fireball.node->setPosition(fireball.from + (fireball.target - fireball.from) * fireball.progress + Vec2(0, arc));
    }
}

void FireballPool::clear()
{
    for (auto& fireball : _pool)
    {
        fireball.active = false;
        fireball.node->setVisible(false);
    }
}

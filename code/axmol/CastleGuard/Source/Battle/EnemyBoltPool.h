#pragma once

#include "axmol.h"
#include "Battle/CombatDamage.h"

#include <functional>
#include <vector>

class EnemyBoltPool
{
public:
    void init(ax::Node* battleRoot);
    void fire(const ax::Vec2& from, const ax::Vec2& target, int damage, MonsterInstanceId source);
    void update(float delta, const std::function<void(int, MonsterInstanceId)>& onHit);
    void clear();

private:
    struct Bolt
    {
        ax::DrawNode* node = nullptr;
        ax::Vec2 velocity;
        ax::Vec2 targetPos;
        int damage = 0;
        MonsterInstanceId source = 0;
        bool active = false;
    };

    std::vector<Bolt> _bolts;
};

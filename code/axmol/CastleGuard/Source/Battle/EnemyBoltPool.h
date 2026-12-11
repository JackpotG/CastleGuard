#pragma once

#include "axmol.h"
#include "Battle/CombatDamage.h"
#include "UI/IconView.h"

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
        IconView* node = nullptr;  // 图集精灵，帧见 BattleFrames::ENEMY_BOLT
        ax::Vec2 velocity;
        ax::Vec2 targetPos;
        int damage = 0;
        MonsterInstanceId source = 0;
        bool active = false;
    };

    std::vector<Bolt> _bolts;
};

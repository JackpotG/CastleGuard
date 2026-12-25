#pragma once

#include "axmol.h"
#include "Battle/WallStrike.h"
#include "UI/IconView.h"

#include <functional>
#include <vector>

class EnemyBoltPool
{
public:
    void init(ax::Node* battleRoot);
    void fire(const ax::Vec2& from, const WallStrike& impact);
    void update(float delta, const std::function<void(const WallStrike&)>& onHit);
    void clear();

private:
    struct Bolt
    {
        IconView* node = nullptr;  // 出手时按箭矢、飞翼火球或冠焰选帧
        ax::Vec2 velocity;
        WallStrike impact;
        bool active = false;
    };

    std::vector<Bolt> _bolts;
};

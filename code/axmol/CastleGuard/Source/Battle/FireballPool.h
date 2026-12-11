#pragma once

#include "UI/IconView.h"
#include "axmol.h"

#include <functional>
#include <vector>

class FireballPool
{
public:
    void init(ax::Node* battleRoot);
    bool launch(const ax::Vec2& from, const ax::Vec2& target);
    void update(float delta, const std::function<void(const ax::Vec2&)>& onImpact);
    void clear();

private:
    struct Fireball
    {
        IconView* node = nullptr;  // 图集精灵，帧见 BattleFrames::FIREBALL
        ax::Vec2 from;
        ax::Vec2 target;
        float progress = 0.0f;
        bool active = false;
    };

    std::vector<Fireball> _pool;
};

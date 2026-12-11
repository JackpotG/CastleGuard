#pragma once

#include "UI/IconView.h"
#include "axmol.h"

#include <vector>

class CombatEffectPool
{
public:
    void init(ax::Node* battleRoot);
    void spawn(int kind, const ax::Vec2& position, float radius, float duration);
    void update(float delta);
    void clear();

private:
    struct Effect
    {
        ax::Node* node = nullptr;   // 位置容器，下挂两个图集精灵
        IconView* body = nullptr;   // 圆盘、雷电或箭雨落痕
        IconView* ring = nullptr;   // 圆环
        float age = 0.0f;
        float duration = 0.0f;
        int kind = 0;
        float radius = 0.0f;
        bool active = false;
    };

    ax::Node* _layer = nullptr;
    std::vector<Effect> _effects;
};

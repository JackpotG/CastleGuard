#pragma once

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
        ax::DrawNode* node = nullptr;
        float age = 0.0f;
        float duration = 0.0f;
        int kind = 0;
        float radius = 0.0f;
        bool active = false;
    };

    ax::Node* _layer = nullptr;
    std::vector<Effect> _effects;
};

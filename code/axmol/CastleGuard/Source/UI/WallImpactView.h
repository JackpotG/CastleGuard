#pragma once

#include "Battle/MonsterAttack.h"
#include "axmol.h"
#include <array>

class IconView;

// 墙沿受击只表现接触点。怪物留在地面，火星在石面之前，设施与神器仍在更上层。
class WallImpactView
{
public:
    void init(ax::Node* world);
    void strike(const ax::Vec2& point, MonsterAction action);
    void advance(float seconds);
    void clear();

private:
    struct Burst
    {
        ax::Node* root = nullptr;
        IconView *glow = nullptr, *star = nullptr;
        std::array<IconView*, 4> chips{};
        float time = 0;
    };
    void prepare(Burst& b);
    static void sample(Burst& b);
    ax::Node* _layer = nullptr;
    std::array<Burst, 12> _bursts{};
    size_t _next = 0;
};

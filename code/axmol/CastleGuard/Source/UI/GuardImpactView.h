#pragma once

#include "Battle/MonsterGuard.h"
#include "axmol.h"
#include <array>

// 战场和手记的单次格挡反馈。对象池只负责挑选空位，计时、碎片和断箭都归这次表现。
class GuardImpactView
{
public:
    void init(ax::Node* parent, int z);
    void play(MonsterGuard::Impact impact, ax::Vec2 center, float scale);
    void advance(float dt);
    void clear();
    float remaining() const { return _remaining; }

private:
    ax::Node* _root = nullptr;
    ax::Sprite *_point = nullptr, *_fletching = nullptr, *_rune = nullptr;
    std::array<ax::Sprite*, 7> _chips{};
    float _remaining = 0, _duration = 0;
    MonsterGuard::Impact _impact;
};

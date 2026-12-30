#pragma once
#include "UI/BowPart.h"
#include <array>

// 神明归来的一次弓心脉冲。只读取圣弓姿态，不触碰射击、祈福或危城状态。
class BowAwakening
{
public:
    void init(ax::Node* rotor);
    void begin();
    void clear();
    void update(float dt, const bow_motion::Pose& pose);

private:
    ax::Node* _root = nullptr;
    BowPart _rays, _ring, _heart;
    std::array<BowPart, 6> _lights, _glints;
    float _elapsed = 0;
};

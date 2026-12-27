#pragma once

#include "UI/BowPart.h"
#include <array>

// 飞羽跟随瞄准，离弦的冲击和金印锚在齐射发生时的方向，后续转火不带走金印。
class BowRelease
{
public:
    void init(ax::Node* pivot, ax::Node* front);
    void launch(float heading, float interval, float time, bool divine);
    void update(const bow_motion::Pose& pose, float dt, float beat, float turn);
    void clear();

private:
    void wings(const bow_motion::Pose& pose, float beat, float turn);
    void imprint();

    ax::Node *_wings = nullptr, *_burst = nullptr, *_foreground = nullptr;
    std::array<std::array<BowPart, 3>, 2> _feathers;
    std::array<BowPart, 2> _sparks;
    BowPart _seal, _edge, _wave, _shock, _flash, _light;
    float _strength = 1, _nextSound = 0, _seconds = 1;
    bool _divine = false;
};

#pragma once

#include "axmol.h"
#include <array>

struct BowPose;

// 一次齐射只有一个离弦方向。光波留在出箭方向，飞羽和蓄光仍随玩家瞄准。
class BowRelease
{
public:
    void init(ax::Node* pivot, ax::Node* rotor);
    void launch(float heading, float interval, float time);
    void update(const BowPose& pose, float pulse, float lift, float beat);

private:
    void spread(float age, float pulse, float lift, float beat);
    void radiate(float age);
    void gather(const BowPose& pose, float pulse);

    ax::Node *_wings = nullptr, *_burst = nullptr;
    std::array<std::array<ax::Sprite*, 3>, 2> _feathers{};
    std::array<ax::Sprite*, 8> _sparks{};
    std::array<ax::Sprite*, 2> _charge{};
    ax::Sprite *_wave = nullptr, *_core = nullptr;
    float _strength = 1.f;
    float _nextSound = 0.f;
};

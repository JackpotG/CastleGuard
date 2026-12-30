#pragma once

#include "UI/BowPart.h"
#include <array>

// 两种操弓形态共用一条连续的弦，金线、蓝光和沿弦移动的星光取样于同一条曲线。
class BowString
{
public:
    void init(ax::Node* body);
    void update(const bow_motion::Pose& pose);

private:
    struct Ribbon
    {
        void init(ax::Node* parent, std::string_view layer);
        void update(const bow_motion::Pose& pose, float alpha = 1);
        ax::Sprite* sprite = nullptr;
        float top = 0, bottom = 0;
    };
    ax::Node* _root = nullptr;
    Ribbon _cord, _light;
    std::array<BowPart, 2> _stars, _pulses;
};

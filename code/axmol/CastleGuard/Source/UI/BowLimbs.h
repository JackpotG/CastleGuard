#pragma once

#include "UI/BowPart.h"
#include "UI/BowString.h"
#include <array>

// 弓臂和弦围绕同一弓心转动。弦钉跟随弓梢，空弦独立回弹。
class BowLimbs
{
public:
    void init(ax::Node* rotor);
    void update(const bow_motion::Pose& pose);

private:
    struct Half
    {
        void init(ax::Node* body, float sign);
        void update(const bow_motion::Pose& pose);
        ax::Node *_arm = nullptr, *_slide = nullptr, *_hinge = nullptr;
        BowPart _wood, _gilt, _inner, _tip, _tipLight, _behind, _heart, _jointLight;
        BowPart _glint;
        BowPart _latchHalo, _latchLight, _linkLight;
    };
    ax::Node *_body = nullptr, *_center = nullptr;
    BowString _string;
    BowPart _heart, _glint;
    std::array<Half, 2> _arms;
};

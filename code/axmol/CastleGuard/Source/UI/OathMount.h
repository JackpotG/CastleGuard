#pragma once

#include "UI/BowMotion.h"
#include "axmol.h"
#include <array>

// 机座锚在城墙上，夹爪逐步向转动中的弓臂对接。弓心从不参与升降。
class OathMount
{
public:
    void init(ax::Node* parent);
    void pose(float deployment, int tier, float turn, float spin, const bow_motion::Pose& bow);

private:
    struct Link
    {
        ax::Sprite* strut = nullptr;
        ax::Sprite* clamp = nullptr;
        ax::Sprite* wheel = nullptr;
    };
    ax::Sprite* _hatch = nullptr;
    ax::Sprite* _gear = nullptr;
    ax::Node* _linkage = nullptr;
    std::array<Link, 2> _links{};
    int _frame = -1;
};

#pragma once

#include "axmol.h"

#include <array>
#include <vector>

// World-space snapshot at release. Motion stops at the wall / firing line.
struct AimTarget
{
    ax::Vec2 center;
    ax::Vec2 velocity;
    float travel;
    float radius;
    bool blocksArrows;
};

struct ArrowPath
{
    ax::Vec2 origin;
    ax::Vec2 direction;
    float contact = -1;  // Negative means clear, zero means blocked at the bow.
    bool damageable = false;
    float guideEnd = -1;  // 当前画面的第一个身体边缘。contact 仍是箭飞抵时的预测。
};

struct ArrowVolley
{
    static constexpr int CAPACITY = 8;
    std::array<ArrowPath, CAPACITY> arrows;
    int count = 0;
    ax::Vec2 aim;
    float speed = 0;
};

class ArrowAim
{
public:
    // Contact within a frame, in relative coordinates. A value above one means no hit.
    static float contactFraction(ax::Vec2 relativeStart, ax::Vec2 relativeEnd, float bodyRadius);
    static ax::Vec2 loadedPosition(int index, int count);
    static ax::Vec2 intercept(ax::Vec2 relative, ax::Vec2 velocity, float travel, float scale, float speed,
                              float wait, float horizon, float quality);
    static float spread(int index, int count);
    void reset() { _targets.clear(); }
    void add(const AimTarget& target) { _targets.push_back(target); }
    ArrowVolley plan(const ax::Vec2& bow, float scale, const ax::Vec2& touch, int count,
                     float speed, bool assist, bool preview) const;

private:
    ax::Vec2 corrected(const ax::Vec2& bow, const ax::Vec2& touch, float speed, float scale, int count) const;
    void predictContact(ArrowPath& path, float speed) const;
    std::vector<AimTarget> _targets;
};

#pragma once

#include "Battle/ResearchSpell.h"
#include "axmol.h"
#include <array>

// 只取样姿态，所有长度均为战场设计单位，角度自竖直向上顺时针旋转。
class SpellMotion
{
public:
    enum class Plane { Ground, Air, Flight };
    struct Layer
    {
        const char* key;
        ax::Vec2 position;
        float sx, sy, angle, opacity;
        uint32_t tint;
        Plane plane;
    };
    struct Pose
    {
        std::array<Layer, 144> layers;
        size_t count = 0;
        void add(const char* key, ax::Vec2 pos, float sx, float sy, float angle = 0,
                 float opacity = 1, uint32_t tint = 0xffffff, Plane plane = Plane::Air);
    };

    static constexpr float lifetime = .59f;
    SpellMotion(const SpellBurst& burst, const ax::Rect& field, uint32_t skySeed = 0);
    bool fieldWide() const;
    bool judgment() const;
    float duration() const;
    void aim(Pose& out, float age) const;
    void prepare(Pose& out, ax::Vec2 origin, float remaining) const;
    void impact(Pose& out, float age) const;
    static void status(Pose& out, const ResearchEnemyStatus& state, ax::Vec2 center, float radius, float phase);

private:
    ax::Vec2 focus(int i) const;
    void boundary(Pose& out, float opacity, float angle) const;
    void fire(Pose& out, float age) const;
    void frost(Pose& out, float age) const;
    void thunder(Pose& out, float age) const;
    SpellBurst _burst;
    ax::Rect _field;
    ax::Vec2 _point;
    uint32_t _tint;
    uint32_t _skySeed;
};

#pragma once

#include "UI/SpellMotion.h"

// 全场终阶法术的构图与分镜。每一击有九个画面支点，战斗依然只结算一段。
class JudgmentMotion
{
public:
    using Pose = SpellMotion::Pose;
    static constexpr int sites = 9;
    static constexpr float iceLife = 1.08f;

    JudgmentMotion(const SpellBurst& burst, const ax::Rect& field, uint32_t skySeed);
    ax::Vec2 site(int i) const;
    void aim(Pose& out, float age) const;
    void sky(Pose& out, float timeFromHit) const;
    void prepare(Pose& out, float remaining, float window) const;
    void impact(Pose& out, float age) const;
    void afterglow(Pose& out, float timeFromHit) const;

private:
    float sample(int i, int channel) const;
    float strength(int i) const;
    float slant(int i) const;
    void meteor(Pose& out, int i, float remaining, bool muted) const;
    void eruption(Pose& out, int i, float age) const;
    void glacier(Pose& out, int i, float age) const;
    void tempest(Pose& out, int i, float age) const;
    SpellBurst _burst;
    ax::Rect _field;
    uint32_t _seed;
    uint32_t _light;
};

#pragma once

#include "Battle/MonsterAttack.h"

#include <array>
#include <cstddef>
#include <cstdint>

// 一帧内所有坐标都相对于原画身体中心，向右、向下为正。渲染时才换到 Axmol 坐标。
// 只有身体使用脚底枢轴，手、武器和挂件的枢轴已经在图集里登记。
struct MonsterLayer
{
    const char* frame = nullptr;
    float x = 0, y = 0, angle = 0;
    float sx = 1, sy = 1;
    int depth = 1;
    uint32_t tint = 0xffffff;
    float opacity = 1;
};

struct MonsterPose
{
    const char* torso = nullptr; // 空表示原立绘
    float x = 0, y = 0, angle = 0;
    float sx = 1, sy = 1;
    static constexpr size_t capacity = 16;
    std::array<MonsterLayer, capacity> layers{};
    size_t count = 0;

    static MonsterPose sample(const AttackCue& cue, bool guarded, bool cracked,
                              float targetX, float targetY, float phase);
};

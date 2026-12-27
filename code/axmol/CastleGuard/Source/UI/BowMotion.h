#pragma once

#include "Battle/BowPose.h"
#include <optional>

namespace bow_motion
{
constexpr float pi = 3.14159265359f;
constexpr float tau = 2.f * pi;
constexpr float degrees = 180.f / pi;

inline float saturate(float x) { return std::clamp(x, 0.f, 1.f); }
inline float ease(float lo, float hi, float x)
{
    const float t = saturate((x - lo) / (hi - lo));
    return t * t * (3.f - 2.f * t);
}
inline float impulse(float t, float lo, float peak, float end)
{
    return ease(lo, peak, t) * (1.f - ease(peak, end, t));
}
inline float cycle(float x) { return x - std::floor(x); }
inline float flare(float p, float from, float to)
{
    const float a = std::sin(pi * ease(from, to, p));
    return a * a;
}

// 以弓座为原点。head 向前、nock 向后均为正。物理箭尖在箭节点原点。
struct Bolt
{
    static constexpr float reach = 52.f;
    float head = reach, nock = 53.f, width = 1.f;
    float length() const { return head + nock; }
    float offset(float distance) const;
    float tailAt(float distance, float scale = 1.f) const
    {
        return scale * length() - BowPose::releaseReach - distance - offset(distance);
    }
};

// 箭头和尾羽共用一组循环帧。尾羽稍迟才划过同一侧，箭杆中段保持干净。
struct WindPose
{
    int headFrame, tailFrame;
    float headAlpha, tailAlpha;

    static WindPose sample(float age, bool divine)
    {
        const int tick = static_cast<int>(age * 50);
        const int frames = divine ? 30 : 8;
        const int lag = divine ? 3 : 2;
        return {tick % frames, (tick + frames - lag) % frames,
                ease(0, .032f, age), .94f * ease(.02f, .068f, age)};
    }
};

// 一次取样供真实弦端、两截弓臂、箭尾与法阵共用。age 是按装填进度映射的分镜时间。
struct Pose
{
    float time, p, age, draw, load;
    float lift, open, flash, rise, follow, height, wings;
    float kick, strike, sx, sy, tip, gap, drift, tilt, lever;
    float tipX, tipY, tail, halfChord;
    Bolt bolt;

    static Pose sample(float time, float handoff, const BowPose& reload, std::optional<float> departingNock = std::nullopt);
};

// 只收拢有可能碰到状态字的羽尖，弓臂和箭的瞄准角始终不受影响。
constexpr float captionCenter = 135.f, captionClearance = 22.f;
float featherFit(float turn, float x, float y, float angle, float width, float height);

// 齐射共用一道金印。它按离弦时刻而非射速计时，箭矢本身没有重复触发入口。
constexpr float sealAt = .033f, sealLife = .171f;
inline int sealFrame(float seconds)
{
    if (seconds < sealAt || seconds >= sealAt + sealLife) return -1;
    return std::min(11, int(12 * (seconds - sealAt) / sealLife));
}
}  // namespace bow_motion

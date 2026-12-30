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

// 交接只听从武器指令。无论战斗是否在前台，推进时间都不能改变目标形态。
class Handoff
{
public:
    // 首次展示前按已保存的指令摆好，避免先播放一次相反方向的交接。
    void prepare(bool mounted)
    {
        *this = {};
        _mounted = mounted;
        _position = mounted ? 0.f : 1.f;
    }
    bool request(bool mounted, bool emergency = false);
    void advance(float dt);
    bool automatic() const { return _mounted; }
    bool crisis() const { return _emergency && _elapsed < _duration; }
    float elapsed() const { return _elapsed; }
    float phase() const { return _duration > 0 ? saturate(_elapsed / _duration) : 1.f; }
    float position() const { return _position; }

private:
    bool _mounted = false, _emergency = false;
    float _position = 1, _elapsed = 0, _duration = 0;
};

// 首次让出教学、横幅的位置。出现过以后，遮挡和恢复不重播提示。
struct CaptionTime
{
    float elapsed = 0;
    float advance(float dt, bool visible, bool automatic)
    {
        if (visible || elapsed > 0.f) elapsed += dt;
        if (!visible) return 0;
        return automatic ? 1.f : 1.f - ease(1.35f, 1.95f, elapsed);
    }
};

// 以弓座为原点。head 向前、nock 向后均为正。物理箭尖在箭节点原点。
struct Bolt
{
    // 原稿的箭镞、箭杆和尾羽固定为一支箭，只有搭弦点随弓弦移动。
    static constexpr float length = 104.f;
    static constexpr float restNock = length - 61.f;
    float nock = restNock, width = 1.f;
    float head() const { return length - nock; }
    float offset(float distance) const;
    float criticalScale(float age, float distance) const;
    float tailAt(float distance, float scale = 1.f) const
    {
        return scale * length - BowPose::releaseReach - distance - offset(distance);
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

// 右侧飞羽在弓座坐标中的姿态。左侧复制相同的变形，再沿中轴镜像。
struct Pinion
{
    float x, y, sx, sy, angle;
};

// 从弦心到右弦钉，u 为横向比例。受拉时两段直弦在箭尾相交，空弦只留中点水平的余振。
struct StringProfile
{
    float pin, pull, wave;
    // 只在弦心附近过渡到水平切线，外段仍向两端绷紧。
    float depth(float u) const
    {
        const float r = 1 - u;
        return pin + r * (pull + wave * (1 + u * r * r));
    }
    float slope(float u) const
    {
        const float r = 1 - u;
        return -pull + wave * (r * r * (1 - 4 * u) - 1);
    }
};

// 一次取样供真实弦端、两截弓臂、箭尾与法阵共用。age 是按装填进度映射的分镜时间。
struct Pose
{
    float time, p, age, draw, load;
    float lift, open, flash, rise, follow, height, wings;
    float kick, strike, sx, sy;
    float rigid, swing;  // 悬弓收紧的程度、每侧整臂绕弓心的转角。
    // 原画第 14 帧的弦钉落在外臂局部 (39, 24)，外臂相对内臂转轴保持这个安装角。
    static constexpr float tip = 24.f, tilt = .0416f;
    float bend, shoulder, hingeX, hingeY, gap, drift, lever;
    float clampX, clampY;  // 机架夹爪和脱扣闪光共用的内臂挂点，位于弓臂局部坐标中。
    float tipX, tipY, tail, halfChord;  // tail 为弓臂求解用的搭箭点，只有搭箭后才约束弦心。
    StringProfile string;
    Bolt bolt;

    static Pose sample(float time, float handoff, const BowPose& reload, std::optional<float> departingNock = std::nullopt);
    Pinion pinion(int rank, float beat) const;
    // 悬弓的金边、晶蓝凹槽及光点共用这道反曲，见 oath-paint.js 的 gildedProfile。
    static float gildedDepth(float u) { return tip * ease(0, 1, u); }

private:
    float blend(float mounted, float divine) const { return (1.f - rigid) * mounted + rigid * divine; }
    void loadBow(float settle, std::optional<float> departingNock);
    void flexLimbs(float settle);
    void solveLimbTips();
    void releaseString(float progress, std::optional<float> departingNock);
};

// 齐射共用一道金印。它按离弦时刻而非射速计时，箭矢本身没有重复触发入口。
constexpr float sealAt = .033f, sealLife = .171f;
inline int sealFrame(float seconds)
{
    if (seconds < sealAt || seconds >= sealAt + sealLife) return -1;
    return std::min(11, int(12 * (seconds - sealAt) / sealLife));
}
}  // namespace bow_motion

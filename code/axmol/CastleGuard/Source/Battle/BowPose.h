#pragma once

#include <algorithm>
#include <cmath>

// A render-only sample of the archer's real reload clock. No delay is added to firing.
struct BowPose
{
    // 战斗中的发射点。长箭只在 UI/BowMotion 中做视觉补偿，预瞄与命中继续使用同一坐标。
    static constexpr float size = .64f, stretch = 1.075f;
    static constexpr float reach = 66 * size * stretch;
    static constexpr float pullDistance = 25 * size * stretch;
    static constexpr float releaseReach = reach - pullDistance;
    static constexpr float nockStart = .23f, pullStart = .275f;

    // 开局和装填完成都停在满弦。只有成功出箭后开始的新冷却才播放松弦。
    float draw = 1.f;
    float arrow = 1.f;
    float progress = 1.f;
    float rebound = 0.f;  // 只在箭离弦后为正。空弦越过静止点的量，与拉弦量互斥。

    // 与原稿 physicalBow 的弦端及搭箭点同坐标。只在新箭搭弦后采样两端的聚光。
    static constexpr float halfSpan = 76 * size * 1.49f;
    float tipDepth() const { return (17 + 10 * draw) * size * stretch; }
    float nockDepth() const { return 29 * size * stretch + pullDistance * draw; }

    // 不搭箭的展示弓停在回弹结束、下一箭尚未施力的边界。战斗开局仍用满弦。
    static BowPose unloaded() { return {0, 0, nockStart, 0}; }

    static BowPose sample(float remaining, float duration, float flightAge = 0)
    {
        if (duration <= 0 || remaining <= 0) return {};
        // 各阶段均按本次射击间隔取样，敏捷、增益与绞盘只需改变真实射击间隔。
        constexpr float releaseEnd = .061f, recoilEnd = .136f;
        constexpr float nockEnd = .49f, fullDraw = .888f;
        // 连射在冷却递减之后发射，当帧箭已经前进。松弦追到同一帧，搭下一箭仍严格看冷却。
        const float clock = std::clamp(1.f - remaining / duration, 0.f, 1.f);
        const float progress = std::max(clock, std::min(nockStart, flightAge / duration));
        const auto ease = [](float t) {
            t = std::clamp(t, 0.f, 1.f);
            return t * t * (3 - 2 * t);
        };
        if (progress < nockStart)
        {
            // 高攻速下也要在搭上下一箭之前收完空弦余震。
            const float release = 1 - ease(progress / releaseEnd);
            const float recoil = progress < recoilEnd ? std::sin(3.14159265f * progress / recoilEnd) : 0.f;
            constexpr float overshoot = .49f;
            const float displacement = release - overshoot * recoil;
            return {std::max(0.f, displacement), 0.f, progress, std::max(0.f, -displacement / overshoot)};
        }
        // 连射时留出满弦姿态，是否能射仍由真实冷却决定。
        const float load = ease((progress - nockStart) / (nockEnd - nockStart));
        const float pull = ease((progress - pullStart) / (fullDraw - pullStart));
        return {.084f * load + .916f * (1.f - std::pow(1.f - pull, 1.23f)), load, progress};
    }
};

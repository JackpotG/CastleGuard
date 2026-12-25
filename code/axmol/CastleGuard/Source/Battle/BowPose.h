#pragma once

#include <algorithm>
#include <cmath>

// A render-only sample of the archer's real reload clock. No delay is added to firing.
struct BowPose
{
    // 箭尖相对弓心的前向距离，满弓就是一次射击的碰撞起点。
    static constexpr float size = .64f, stretch = 1.075f;
    static constexpr float reach = 66 * size * stretch;
    static constexpr float pullDistance = 25 * size * stretch;
    static constexpr float releaseReach = reach - pullDistance;

    // 开局和装填完成都停在满弦。只有成功出箭后开始的新冷却才播放松弦。
    float draw = 1.f;
    float arrow = 1.f;
    float progress = 1.f;
    float rebound = 0.f;  // 只在箭离弦后为正。空弦越过静止点的量，与拉弦量互斥。

    // 与原稿 physicalBow 的弦端及搭箭点同坐标。只在新箭搭弦后采样两端的聚光。
    static constexpr float halfSpan = 76 * size * 1.49f;
    float tipDepth() const { return (17 + 10 * draw) * size * stretch; }
    float nockDepth() const { return 29 * size * stretch + pullDistance * draw; }

    static BowPose sample(float remaining, float duration)
    {
        if (duration <= 0 || remaining <= 0) return {};
        // 各阶段均按本次射击间隔取样，敏捷、增益与绞盘只需改变真实射击间隔。
        const float progress = std::clamp(1.f - remaining / duration, 0.f, 1.f);
        const auto ease = [](float t) {
            t = std::clamp(t, 0.f, 1.f);
            return t * t * (3 - 2 * t);
        };
        constexpr float releaseEnd = .07f, recoilEnd = .145f;
        constexpr float nockStart = .54f, nockEnd = .79f, fullDraw = .90f;
        if (progress < nockStart)
        {
            // 高攻速下也要在搭上下一箭之前收完空弦余震。
            const float release = 1 - ease(progress / releaseEnd);
            const float recoil = progress < recoilEnd ? std::sin(3.14159265f * progress / recoilEnd) : 0.f;
            constexpr float overshoot = .54f;  // spring-3 画稿的反向形变量
            const float displacement = release - overshoot * recoil;
            return {std::max(0.f, displacement), 0.f, progress, std::max(0.f, -displacement / overshoot)};
        }
        // 连射时留出满弦姿态，进度环继续走到真实冷却结束。
        const float load = ease((progress - nockStart) / (nockEnd - nockStart));
        const float pull = ease((progress - nockStart) / (fullDraw - nockStart));
        return {.13f * load + .87f * pull, load, progress};
    }
};

#include "UI/BowMotion.h"
#include "Scene/KingdomLayout.h"

namespace bow_motion
{
float featherFit(float turn, float x, float y, float angle, float width, float height)
{
    // 图稿 Y 向下，先投影铰点，再求羽尖相对于铰点向上的投影长度。
    const float hinge = -x * std::sin(turn) - y * std::cos(turn);
    const float up = std::max(0.f, -width * std::sin(turn + angle))
                   + std::max(0.f, height * std::cos(turn + angle));
    const float room = captionCenter - captionClearance - hinge;
    return up <= room ? 1.f : saturate(room / up);
}

float Bolt::offset(float distance) const
{
    // 视觉箭尖的额外长度在墙内收回。斜射、多箭仍沿每支箭各自的射线前进。
    constexpr float insideWall = kingdom_layout::pivotDepth - BowPose::releaseReach;
    return (head - BowPose::releaseReach) * (1.f - saturate(distance / insideWall));
}

Pose Pose::sample(float time, float handoff, const BowPose& reload, std::optional<float> departingNock)
{
    Pose v{};
    v.p = saturate(handoff);
    v.time = time;
    v.age = reload.progress * .79f;
    v.draw = reload.draw - .49f * reload.rebound;
    v.load = reload.arrow;
    const float t = v.age, d = v.draw;
    v.lift = ease(.14f, .77f, v.p);
    v.open = ease(.395f, .795f, v.p) + .065f * flare(v.p, .65f, .94f);
    v.flash = flare(v.p, .14f, .92f);
    const float phase = (time - 1.62f) * pi;
    v.rise = std::cos(phase);
    v.follow = std::cos(phase - .84f);
    const float settle = flare(v.open, .12f, .97f);
    v.strike = impulse(t, 0, .038f, .148f);
    v.kick = impulse(t, 0, .048f, .161f) - .34f * impulse(t, .105f, .188f, .328f);
    const float flex = impulse(t, 0, .058f, .158f) - .32f * impulse(t, .099f, .173f, .27f);
    const float vibration = impulse(t, .074f, .131f, .187f) - .46f * impulse(t, .142f, .19f, .25f);
    v.height = v.lift * (9 + 2.32f * v.rise) + settle * 1.2f - 5.1f * v.open * v.kick;
    v.wings = v.open * (3.3f * std::cos(phase - 1.25f) + .55f * settle);
    const float lag = v.open * (2.25f * v.rise - 2.8f * v.follow);
    const float size = 1 + .11f * v.lift;
    const float tension = ease(0, 1, d);
    v.sx = .9536f * size * (1 - .055f * tension);
    v.sy = .688f * size;
    v.tip = 16 + 7.8f * d - 2.8f * v.open * flex + .91f * vibration;
    v.gap = v.open * (14.85f + 1.06f * v.follow - .8f * (1 - d) + .7f * settle + 1.8f * flex);
    v.drift = v.open * (-5.2f + lag + 1.5f * (1 - d) - 2.5f * flex);
    v.tilt = v.open * (-.188f - .028f * v.follow + .052f * (1 - d) - .024f * settle - .041f * flex);

    v.bolt.head = Bolt::reach + 4.f * (1.f - saturate(d));
    v.bolt.width = 1.f + .07f * v.lift;
    const float depth = v.bolt.width - v.height / (.688f * 95) + .06f * v.lift * (1.f - tension);
    const float pull = (16 + 4.1f * v.lift) * saturate(d);
    v.bolt.nock = (-66 + 25 * d) * .688f + .688f * 95 * depth + pull + (3.2f + 1.6f * v.lift) * vibration;
    // 最初几帧受真实飞箭约束。只移动空弦，不能使箭速或射击冷却等待动画。
    if (t < .078f && departingNock && *departingNock > 0.f)
        v.bolt.nock = *departingNock + std::max(0.f, v.bolt.nock - *departingNock) * ease(.019f, .054f, t);
    v.tail = (v.bolt.nock + v.height) / v.sy;
    v.tipY = v.drift + 39 * std::sin(v.tilt) + v.tip * std::cos(v.tilt);
    v.halfChord = .9536f * size * (76 + 21.1f * v.open);
    const float depthDiff = (v.tail - v.tipY) * v.sy;
    v.tipX = std::sqrt(std::max(0.f, v.halfChord * v.halfChord - depthDiff * depthDiff)) / v.sx;
    v.lever = (v.tipX - 37 - v.gap) / (39 * std::cos(v.tilt) - v.tip * std::sin(v.tilt));
    return v;
}
}  // namespace bow_motion

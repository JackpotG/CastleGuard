#include "Battle/ArrowAim.h"
#include "Battle/BowPose.h"

#include <algorithm>
#include <cmath>
#include <limits>

using ax::Vec2;

namespace
{
constexpr float HIT_MARGIN = 6.0f;
constexpr float FORWARD = BowPose::releaseReach;
constexpr float SPACING = 6.0f;
constexpr float SPREAD = 0.10f;
constexpr float TOUCH_MARGIN = 15.0f;
constexpr float MAX_TURN = 3.0f * 3.14159265f / 180.0f;
float centered(int index, int count) { return index - (count - 1) * 0.5f; }

// First non-negative time satisfying |relative + velocity*t| = radius + growth*t.
// A growing circle gives interception time. A fixed circle gives arrow contact.
float intersection(Vec2 relative, Vec2 velocity, float radius, float growth)
{
    const float a = velocity.lengthSquared() - growth * growth;
    const float b = relative.dot(velocity) - radius * growth;
    const float c = relative.lengthSquared() - radius * radius;
    if (c <= 0) return 0;
    const float d = b * b - a * c;
    if (d >= 0 && (a < 0 || b < 0)) return c / (std::sqrt(d) - b);
    return std::numeric_limits<float>::infinity();
}

float stopTime(const AimTarget& target)
{
    const float speed = target.velocity.length();
    return speed > 0 ? target.travel / speed : 0;
}
}

Vec2 ArrowAim::intercept(Vec2 relative, Vec2 velocity, float travel, float scale, float speed,
                         float wait, float horizon, float quality)
{
    if (speed <= 0 || velocity.lengthSquared() <= 0) return relative;
    const float stop = std::min(horizon, travel / velocity.length());
    const float delay = std::clamp(wait, 0.f, stop);
    const float flight = intersection(relative + velocity * delay, velocity, FORWARD * scale, speed);
    return relative + velocity * (std::min(stop, delay + flight) * quality);
}

float ArrowAim::contactFraction(Vec2 relativeStart, Vec2 relativeEnd, float bodyRadius)
{
    return intersection(relativeStart, relativeEnd - relativeStart, bodyRadius + HIT_MARGIN, 0);
}

float ArrowAim::spread(int index, int count) { return centered(index, count) * SPREAD; }

Vec2 ArrowAim::loadedPosition(int index, int count)
{
    const float angle = spread(index, count);
    return Vec2(-std::sin(angle), std::cos(angle)) * FORWARD - Vec2(centered(index, count) * SPACING, 0);
}

Vec2 ArrowAim::corrected(const Vec2& bow, const Vec2& touch, float speed, float scale, int count) const
{
    const auto raw = touch - bow;
    const AimTarget* chosen = nullptr;
    float best = std::numeric_limits<float>::infinity();
    for (const auto& target : _targets)
    {
        const float distance = (touch - target.center).lengthSquared();
        const float range = target.radius + TOUCH_MARGIN;
        if (distance > range * range || distance >= best || raw.dot(target.center - bow) <= 0) continue;
        best = distance;
        chosen = &target;
    }
    if (!chosen || chosen->blocksArrows) return touch;
    const Vec2 delta = chosen->center - bow;
    const float time = std::min(stopTime(*chosen), intersection(delta, chosen->velocity, FORWARD * scale, speed));
    const Vec2 lead = delta + chosen->velocity * time;
    if (raw.dot(lead) <= 0) return touch;
    // Bound the correction even when the player taps very close to the bow.
    const float angle = std::atan2(raw.x * lead.y - raw.y * lead.x, raw.dot(lead));
    // Even volleys have no centre arrow. Align the nearest actual shaft, keeping its
    // lateral mount offset and the spread of all the other arrows unchanged.
    float correction = angle;
    if (count > 1)
    {
        const float distance = lead.length();
        correction = std::numeric_limits<float>::infinity();
        for (int i = 0; i < count; ++i)
        {
            const float offset = spread(i, count);
            const float lateral = centered(i, count) * SPACING * scale * std::cos(offset);
            const float turn = angle - offset - std::asin(std::clamp(lateral / distance, -1.0f, 1.0f));
            if (std::abs(turn) < std::abs(correction)) correction = turn;
        }
    }
    const float turn = std::clamp(correction, -MAX_TURN, MAX_TURN);
    return bow + Vec2(raw.x * std::cos(turn) - raw.y * std::sin(turn),
                      raw.x * std::sin(turn) + raw.y * std::cos(turn));
}

void ArrowAim::predictContact(ArrowPath& path, float speed) const
{
    const Vec2 velocity = path.direction * speed;
    float first = std::numeric_limits<float>::infinity();
    for (const auto& target : _targets)
    {
        const Vec2 relative = target.center - path.origin;
        // 迎面而来的怪物要到数十像素之后才与箭相遇。虚线跟眼前的轮廓相接，
        // 不沿用预测时间或碰撞宽限。尚未进入这条射线的横移目标只影响命中颜色。
        const float edge = intersection(relative, -path.direction, target.radius, 0);
        if (std::isfinite(edge) && (path.guideEnd < 0 || edge < path.guideEnd)) path.guideEnd = edge;
        const float radius = target.radius + HIT_MARGIN;
        const float stop = stopTime(target);
        float time = intersection(relative, target.velocity - velocity, radius, 0);
        if (time > stop)
            time = stop + intersection(relative + (target.velocity - velocity) * stop, -velocity, radius, 0);
        if (time >= first) continue;
        first = time;
        path.contact = speed * time;
        path.damageable = !target.blocksArrows;
    }
}

ArrowVolley ArrowAim::plan(const Vec2& bow, float scale, const Vec2& touch, int count,
                           float speed, bool assist, bool preview) const
{
    ArrowVolley volley;
    if ((touch - bow).lengthSquared() < 1.0f) return volley;
    volley.speed = speed;
    volley.count = std::clamp(count, 1, ArrowVolley::CAPACITY);
    volley.aim = assist && speed > 0 ? corrected(bow, touch, speed, scale, volley.count) : touch;
    const Vec2 middle = volley.aim - bow;
    const float angle = std::atan2(middle.y, middle.x);
    for (int i = 0; i < volley.count; ++i)
    {
        auto& path = volley.arrows[i];
        const float a = angle + spread(i, volley.count);
        path.direction = Vec2(std::cos(a), std::sin(a));
        path.origin = bow + (path.direction * FORWARD +
            Vec2(-std::sin(angle), std::cos(angle)) * (centered(i, volley.count) * SPACING)) * scale;
        if (preview && speed > 0) predictContact(path, speed);
    }
    return volley;
}

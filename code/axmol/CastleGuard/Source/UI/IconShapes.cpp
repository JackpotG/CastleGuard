#include "UI/IconShapes.h"

#include <algorithm>
#include <cmath>

using namespace ax;

namespace icon_shapes
{
namespace
{
constexpr float PI = 3.14159265358979f;

float radians(float degrees) { return degrees * PI / 180.0f; }

// 以 center 为圆心，从 fromDegrees 到 toDegrees 的弧上的点，含两端，共 steps + 1 个。
void appendArc(Polygon& out, const Vec2& center, float radius, float fromDegrees, float toDegrees, int steps)
{
    for (int i = 0; i <= steps; ++i)
        out.push_back(polar(center, radius, fromDegrees + (toDegrees - fromDegrees) * static_cast<float>(i) / static_cast<float>(steps)));
}

// 弧带一端的半圆：圆心在端面中点，朝 outward 方向鼓出去。
Polygon cap(const Vec2& center, float radius, float outwardDegrees, int steps)
{
    Polygon result;
    appendArc(result, center, radius, outwardDegrees - 90.0f, outwardDegrees + 90.0f, steps);
    return result;
}
}  // namespace

Vec2 polar(const Vec2& center, float radius, float degrees)
{
    return center + Vec2(std::cos(radians(degrees)) * radius, std::sin(radians(degrees)) * radius);
}

std::vector<Polygon> arcBand(const Vec2& center, float radius, float thickness, float fromDegrees, float toDegrees,
                             bool roundStart, bool roundEnd, float stepDegrees)
{
    std::vector<Polygon> result;
    const float sweep = toDegrees - fromDegrees;
    const int steps = std::max(1, static_cast<int>(std::ceil(std::abs(sweep) / std::max(stepDegrees, 1.0f))));
    const float inner = radius - thickness * 0.5f, outer = radius + thickness * 0.5f;
    for (int i = 0; i < steps; ++i)
    {
        const float a = fromDegrees + sweep * static_cast<float>(i) / static_cast<float>(steps);
        const float b = fromDegrees + sweep * static_cast<float>(i + 1) / static_cast<float>(steps);
        result.push_back({polar(center, inner, a), polar(center, outer, a), polar(center, outer, b), polar(center, inner, b)});
    }
    // 端头半圆朝外：行进方向是角度增加则切线为 (-sin, cos)，减小则相反；起点端朝行进的反方向，终点端朝行进方向。
    const float direction = sweep >= 0.0f ? 1.0f : -1.0f;
    const auto tangentDegrees = [&](float angle) { return angle + 90.0f * direction; };
    if (roundStart)
        result.push_back(cap(polar(center, radius, fromDegrees), thickness * 0.5f, tangentDegrees(fromDegrees) + 180.0f, 8));
    if (roundEnd)
        result.push_back(cap(polar(center, radius, toDegrees), thickness * 0.5f, tangentDegrees(toDegrees), 8));
    return result;
}

Polygon roundedRect(const Vec2& low, const Vec2& high, float radius, int corners, int cornerSegments)
{
    radius = std::max(0.0f, std::min(radius, std::min(high.x - low.x, high.y - low.y) * 0.5f));
    const int steps = std::max(1, cornerSegments);
    Polygon result;
    // 逆时针：右下、右上、左上、左下，每个角一段 90 度的弧，或一个直角点。
    const auto corner = [&](int flag, const Vec2& cornerPoint, const Vec2& arcCenter, float fromDegrees) {
        if ((corners & flag) != 0 && radius > 0.0f) appendArc(result, arcCenter, radius, fromDegrees, fromDegrees + 90.0f, steps);
        else result.push_back(cornerPoint);
    };
    corner(CORNER_BOTTOM_RIGHT, Vec2(high.x, low.y), Vec2(high.x - radius, low.y + radius), -90.0f);
    corner(CORNER_TOP_RIGHT, high, Vec2(high.x - radius, high.y - radius), 0.0f);
    corner(CORNER_TOP_LEFT, Vec2(low.x, high.y), Vec2(low.x + radius, high.y - radius), 90.0f);
    corner(CORNER_BOTTOM_LEFT, low, Vec2(low.x + radius, low.y + radius), 180.0f);
    return result;
}

Polygon arch(const Vec2& bottomCenter, float halfWidth, float height, int segments)
{
    const float shoulder = std::max(0.0f, height - halfWidth);
    Polygon result{bottomCenter + Vec2(-halfWidth, 0.0f), bottomCenter + Vec2(halfWidth, 0.0f)};
    appendArc(result, bottomCenter + Vec2(0.0f, shoulder), halfWidth, 0.0f, 180.0f, std::max(2, segments));
    return result;
}

Polygon disc(const Vec2& center, float radius, int sides)
{
    Polygon result;
    const int count = std::max(3, sides);
    for (int i = 0; i < count; ++i) result.push_back(polar(center, radius, 360.0f * static_cast<float>(i) / static_cast<float>(count)));
    return result;
}

Part part(const Polygon& polygon, const Color4F& color, bool castsShadow)
{
    return Part{{polygon}, color, castsShadow};
}

Part part(std::vector<Polygon> polygons, const Color4F& color, bool castsShadow)
{
    return Part{std::move(polygons), color, castsShadow};
}

void fill(DrawNode* node, const Polygon& polygon, const Color4F& color, const Vec2& offset)
{
    if (polygon.size() < 3) return;
    Polygon moved = polygon;
    for (auto& point : moved) point += offset;
    node->drawSolidPoly(moved.data(), static_cast<unsigned int>(moved.size()), color);
}

void paint(DrawNode* node, const std::vector<Part>& parts, const Vec2& offset, const Vec2& shadowOffset,
           const Color4F& shadowColor)
{
    for (const auto& item : parts)
        if (item.castsShadow)
            for (const auto& polygon : item.polygons) fill(node, polygon, shadowColor, offset + shadowOffset);
    for (const auto& item : parts)
        for (const auto& polygon : item.polygons) fill(node, polygon, item.color, offset);
}
}  // namespace icon_shapes

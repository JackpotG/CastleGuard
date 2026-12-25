#pragma once

#include "UI/IconSheet.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <vector>

namespace monster_paint
{
using ax::Color4F;
using ax::DrawNode;
using ax::Vec2;

// 原稿按身体中心取原点，向下为正，脚底在 y=25。转换只发生在烘焙时。
// 武器、法杖和翅膀可以伸出身体，不能改变怪物的战斗半径或脚底锚点。
using Pigment          = std::uint32_t;
constexpr float RADIUS = 25.0f;
constexpr float TURN   = 6.28318530718f;
constexpr Pigment INK = 0x361b33, GOLD = 0xffbd57, LIGHT = 0xfff1b3, BRASS = 0xb96628;
constexpr Pigment IRON = 0x293349, STEEL = 0x537389, SILVER = 0xb7e8ec, SPARK = 0xfffde2;

inline Color4F rgb(Pigment hex)
{
    return Color4F(((hex >> 16) & 255) / 255.0f, ((hex >> 8) & 255) / 255.0f, (hex & 255) / 255.0f, 1.0f);
}

struct Palette
{
    Pigment glow;
    Pigment body;
    Pigment shade;
};

constexpr Palette EMBER   = {0xff9250, 0xdb363a, 0x7e1836};
constexpr Palette RUSH    = {0xffeb87, 0xff9126, 0xb53821};
constexpr Palette ARCHER  = {0xeaa3ff, 0x9d49bc, 0x54286c};
constexpr Palette COAL    = {0x9291a1, 0x464059, 0x1f192d};
constexpr Palette AIR     = {0xffab7a, 0xd64659, 0x712039};
constexpr Palette MOSS    = {0xe1fc8a, 0x54be74, 0x176458};
constexpr Palette RIFT    = {0xffb1d1, 0xe34584, 0x962365};
constexpr Palette RAGE    = {0xff733e, 0xb91e28, 0x5d1026};
constexpr Palette MIST    = {0xffffff, 0xb0eff5, 0x5786ba};
constexpr Palette SORCERY = {0xc390ff, 0x6d3aab, 0x342256};
constexpr Palette AMBER   = {0xfffcb1, 0xffc340, 0xb75819};
constexpr Palette ROYAL   = {0xf883b3, 0x922450, 0x451539};

// 所有线宽、镜像和渐变都按同一原稿单位换算。只在导出器中生成顶点。
struct Brush
{
    DrawNode* node;
    float unit;
    float side = 1;

    Vec2 center{};

    Brush reflected() const { return {node, unit, -side, center}; }
    Vec2 at(Vec2 v) const { return {unit * (side * v.x - center.x), unit * (center.y - v.y)}; }

    void stroke(std::initializer_list<Vec2> path, Pigment color, float width) const
    {
        auto p = path.begin();
        for (auto q = p + 1; q != path.end(); ++p, ++q)
            node->drawSegment(at(*p), at(*q), std::max(1.01f, width * unit), rgb(color));
    }

    void shape(std::initializer_list<Vec2> points, Pigment color, float border = 0, Pigment rim = INK) const
    {
        std::vector<Vec2> vertices;
        vertices.reserve(points.size());
        for (auto p : points)
            vertices.push_back(at(p));
        node->drawSolidPoly(vertices.data(), static_cast<unsigned>(vertices.size()), rgb(color));
        if (border > 0)
        {
            auto last = vertices.back();
            for (const auto& p : vertices)
            {
                node->drawSegment(last, p, std::max(1.01f, border * unit), rgb(rim));
                last = p;
            }
        }
    }

    void bead(float x, float y, float radius, Pigment color) const
    {
        node->drawSolidCircle(at({x, y}), unit * radius, 0, radius > 5 ? 32 : 14, rgb(color));
    }

    void rim(float radius, float width, Pigment color) const
    {
        // drawCircle 的厚度参数由中心线向两侧各扩展一份。
        const float scaled = width * unit * .5f;
        node->drawCircle(Vec2::ZERO, radius * unit, 0, 64, false, rgb(color), scaled);
    }

    void gradient(Vec2 center, Vec2 size, Palette palette) const
    {
        constexpr int count = 36;
        const auto light = rgb(palette.glow), dark = rgb(palette.shade), mid = rgb(palette.body);
        const auto peak  = at(center + Vec2(-size.x * .36f, -size.y * .53f));
        const auto point = [&](float t) { return at(center + Vec2(size.x * std::cos(t), size.y * std::sin(t))); };
        const auto shade = [&](float t) {
            float f = std::clamp(.46f + .52f * std::sin(t + .4f), 0.f, 1.f);
            return Color4F(mid.r + f * (dark.r - mid.r), mid.g + f * (dark.g - mid.g), mid.b + f * (dark.b - mid.b), 1);
        };
        for (int i = 0; i < count; ++i)
        {
            const float a = TURN * i / count, b = TURN * (i + 1) / count;
            const Vec2 triangle[]{peak, point(a), point(b)};
            const Color4F colors[]{light, shade(a), shade(b)};
            node->drawColoredTriangle(triangle, colors);
        }
    }
};

// 半宽、半高按原稿像素指定。原稿向下为正，烘焙时将关节设为精灵旋转中心。
template <class Paint>
IconSheet::Entry piece(const char* frame, float halfWidth, float halfHeight, Vec2 center, Vec2 joint, Paint paint)
{
    IconSheet::Entry entry;
    entry.frame = frame;
    entry.half = halfHeight;
    entry.halfX = halfWidth;
    entry.reference = RADIUS;
    entry.page = IconSheet::PAGE_ACTIONS;
    entry.pivot = {joint.x - center.x, center.y - joint.y};
    entry.draw = [paint, center](DrawNode* node, const Color4F&) { paint(Brush{node, 1, 1, center}); };
    return entry;
}

void appendStrikeArt(std::vector<IconSheet::Entry>& parts);
}  // namespace monster_paint

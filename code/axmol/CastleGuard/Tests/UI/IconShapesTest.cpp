#include "UI/IconSheet.h"
#include "UI/IconShapes.h"
#include "UI/PanelArt.h"
#include "UI/UpgradeVisuals.h"
#include "doctest/doctest.h"

#include <algorithm>
#include <cmath>

namespace
{
using icon_shapes::Polygon;

// 每个拐角同向（叉积不出现异号），即凸多边形；DrawNode 按扇形剖分，凹的会画错。
bool isConvex(const Polygon& polygon)
{
    const size_t n = polygon.size();
    if (n < 3) return false;
    bool positive = false, negative = false;
    for (size_t i = 0; i < n; ++i)
    {
        const auto& a = polygon[i];
        const auto& b = polygon[(i + 1) % n];
        const auto& c = polygon[(i + 2) % n];
        const float cross = (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x);
        if (cross > 1e-3f) positive = true;
        if (cross < -1e-3f) negative = true;
    }
    return !(positive && negative);
}

float distance(const ax::Vec2& a, const ax::Vec2& b) { return (a - b).length(); }
}  // namespace

TEST_SUITE("IconShapes")
{
    TEST_CASE("an arc band is a run of convex quads between the inner and outer radius")
    {
        const ax::Vec2 center(3.0f, -2.0f);
        const auto band = icon_shapes::arcBand(center, 10.0f, 4.0f, 0.0f, 180.0f);
        CHECK(band.size() == 30);  // 每 6 度一块
        for (const auto& quad : band)
        {
            CHECK(quad.size() == 4);
            CHECK(isConvex(quad));
            for (const auto& point : quad)
            {
                const float d = distance(point, center);
                CHECK(d >= 8.0f - 1e-3f);
                CHECK(d <= 12.0f + 1e-3f);
            }
        }
    }

    TEST_CASE("an arc band runs clockwise when the end angle is below the start angle")
    {
        const auto band = icon_shapes::arcBand(ax::Vec2::ZERO, 10.0f, 4.0f, 90.0f, 0.0f);
        REQUIRE_FALSE(band.empty());
        // 从正上方出发，第一块在 90 度附近，最后一块在 0 度附近，中间顺时针经过 45 度。
        CHECK(band.front()[0].y > band.back()[0].y);
        CHECK(band.front()[0].x < band.back()[0].x);
    }

    TEST_CASE("a rounded end cap bulges away from the band, and a square end has none")
    {
        const ax::Vec2 center = ax::Vec2::ZERO;
        const auto plain = icon_shapes::arcBand(center, 10.0f, 4.0f, 0.0f, 90.0f);
        const auto capped = icon_shapes::arcBand(center, 10.0f, 4.0f, 0.0f, 90.0f, true, true);
        REQUIRE(capped.size() == plain.size() + 2);
        const auto& startCap = capped[plain.size()];
        const auto& endCap = capped[plain.size() + 1];
        CHECK(isConvex(startCap));
        CHECK(isConvex(endCap));
        // 逆时针扫：起点在 0 度（右侧），端头向下鼓（行进反方向）；终点在 90 度（顶部），端头向左鼓。
        const float startLow = std::min_element(startCap.begin(), startCap.end(), [](auto& a, auto& b) { return a.y < b.y; })->y;
        const float endLeft = std::min_element(endCap.begin(), endCap.end(), [](auto& a, auto& b) { return a.x < b.x; })->x;
        CHECK(startLow == doctest::Approx(-2.0f).epsilon(0.05));
        CHECK(endLeft == doctest::Approx(-2.0f).epsilon(0.05));
        for (const auto& point : startCap) CHECK(distance(point, ax::Vec2(10.0f, 0.0f)) <= 2.0f + 1e-3f);
    }

    TEST_CASE("a rounded rectangle is convex, fills its box, and keeps square corners where asked")
    {
        const ax::Vec2 low(-5.0f, -3.0f), high(7.0f, 4.0f);
        const auto all = icon_shapes::roundedRect(low, high, 2.0f);
        CHECK(isConvex(all));
        float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
        for (const auto& p : all)
        {
            minX = std::min(minX, p.x);
            maxX = std::max(maxX, p.x);
            minY = std::min(minY, p.y);
            maxY = std::max(maxY, p.y);
        }
        CHECK(minX == doctest::Approx(-5.0f));
        CHECK(maxX == doctest::Approx(7.0f));
        CHECK(minY == doctest::Approx(-3.0f));
        CHECK(maxY == doctest::Approx(4.0f));
        // 圆角的角没有顶点落在方角上。
        const auto hasPoint = [](const icon_shapes::Polygon& polygon, const ax::Vec2& at) {
            return std::any_of(polygon.begin(), polygon.end(), [&](const ax::Vec2& p) { return distance(p, at) < 1e-3f; });
        };
        CHECK_FALSE(hasPoint(all, high));
        const auto leftRound = icon_shapes::roundedRect(low, high, 2.0f,
                                                        icon_shapes::CORNER_BOTTOM_LEFT | icon_shapes::CORNER_TOP_LEFT);
        CHECK(isConvex(leftRound));
        CHECK(hasPoint(leftRound, high));
        CHECK(hasPoint(leftRound, ax::Vec2(high.x, low.y)));
        CHECK_FALSE(hasPoint(leftRound, low));
    }

    TEST_CASE("an oversized corner radius is clamped to half the short side")
    {
        const auto capsule = icon_shapes::roundedRect(ax::Vec2(-10.0f, -2.0f), ax::Vec2(10.0f, 2.0f), 50.0f);
        CHECK(isConvex(capsule));
        for (const auto& p : capsule)
        {
            CHECK(p.y >= -2.0f - 1e-3f);
            CHECK(p.y <= 2.0f + 1e-3f);
        }
    }

    TEST_CASE("an arch stands on its base and is rounded on top")
    {
        const auto arch = icon_shapes::arch(ax::Vec2(0.0f, -16.0f), 4.0f, 11.0f);
        CHECK(isConvex(arch));
        float top = -1e9f, bottom = 1e9f;
        for (const auto& p : arch)
        {
            top = std::max(top, p.y);
            bottom = std::min(bottom, p.y);
            CHECK(std::abs(p.x) <= 4.0f + 1e-3f);
        }
        CHECK(bottom == doctest::Approx(-16.0f));
        CHECK(top == doctest::Approx(-5.0f));
    }

    TEST_CASE("a disc keeps every point on its radius")
    {
        const ax::Vec2 center(1.0f, 2.0f);
        const auto disc = icon_shapes::disc(center, 3.0f, 16);
        CHECK(disc.size() == 16);
        CHECK(isConvex(disc));
        for (const auto& p : disc) CHECK(distance(p, center) == doctest::Approx(3.0f));
    }

    TEST_CASE("the settlement glyphs and the padlock are baked finer than the default")
    {
        for (const char* frame : {panel_art::RESTART, panel_art::NEXT, panel_art::HOME})
        {
            INFO(frame);
            const auto* entry = IconSheet::find(frame);
            REQUIRE(entry != nullptr);
            CHECK(IconSheet::bakeScale(*entry) == 3.0f);
        }
        using UpgradeVisuals::StatusIcon;
        for (const int radius : UpgradeVisuals::STATUS_RADII)
        {
            INFO("radius = " << radius);
            const auto* lock = IconSheet::find(UpgradeVisuals::statusFrame(StatusIcon::Lock, radius));
            const auto* check = IconSheet::find(UpgradeVisuals::statusFrame(StatusIcon::Check, radius));
            REQUIRE(lock != nullptr);
            REQUIRE(check != nullptr);
            CHECK(IconSheet::bakeScale(*lock) == UpgradeVisuals::LOCK_BAKE_SCALE);
            CHECK(IconSheet::bakeScale(*check) == IconSheet::BAKE_SCALE);
        }
    }
}

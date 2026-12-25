#include "Battle/ArrowAim.h"
#include "Battle/BowPose.h"
#include "Scene/KingdomLayout.h"
#include "UI/BattleHudLayout.h"
#include "doctest/doctest.h"

#include <cmath>

using ax::Rect;
using ax::Size;
using ax::Vec2;

TEST_SUITE("Kingdom layout")
{
    TEST_CASE("the upper edge of the wall remains at the top of the city with a single bow pivot")
    {
        for (const auto& size : {Size(720,1280), Size(360,640), Size(720,1560), Size(768,1024)})
        {
            const Rect viewport(Vec2(13,29), size);
            const float wall = viewport.getMinY() + castle_world_layout::obliqueWallTop(size);
            const float pan = castle_world_layout::cityPanDistance(size);
            CHECK(wall + pan == doctest::Approx(viewport.getMaxY()));
            const auto pivot = kingdom_layout::bowPivot(viewport, wall);
            const auto city = kingdom_layout::bowPivot(viewport, viewport.getMaxY());
            CHECK(pivot.x == doctest::Approx(viewport.getMidX()));
            CHECK(city.x == doctest::Approx(pivot.x));
            CHECK(city.y == doctest::Approx(pivot.y + pan));
            CHECK_LT(pivot.y, wall);
            CHECK_GT(pivot.y, viewport.getMinY());
        }
    }

    TEST_CASE("nocked tips and release origins stay inside the wall for every spread, draw and heading")
    {
        ArrowAim aim;
        for (const auto& size : {Size(720,1280), Size(360,640), Size(720,1560), Size(768,1024)})
        {
            const Rect viewport(Vec2(9,17), size);
            const float wall = viewport.getMinY() + castle_world_layout::obliqueWallTop(size);
            const auto pivot = kingdom_layout::bowPivot(viewport, wall);
            const float scale = kingdom_layout::wallScale(size);
            for (int n = 1; n <= ArrowVolley::CAPACITY; ++n)
            {
                // 任意角度的 y 分量都不会超过长度。两个端点覆盖弦从放松到拉满的全部中间位置。
                for (int i = 0; i < n; ++i)
                {
                    const auto loaded = ArrowAim::loadedPosition(i, n);
                    const auto relaxed = loaded + Vec2(0, BowPose::pullDistance);
                    const float bound = std::max(loaded.length(), relaxed.length());
                    CHECK_LT(pivot.y + bound * scale + 6.f, wall);
                }
                for (int deg = 0; deg <= 180; deg += 5)
                {
                    const float angle = deg * .01745329252f;
                    const Vec2 target = pivot + Vec2(std::cos(angle), std::sin(angle)) * 350;
                    const auto volley = aim.plan(pivot, scale, target, n, 650, false, false);
                    REQUIRE_EQ(volley.count, n);
                    for (int i = 0; i < n; ++i)
                    {
                        const auto mount = ArrowAim::loadedPosition(i, n);
                        const Vec2 fromBow(std::sin(angle) * mount.x + std::cos(angle) * mount.y,
                                          -std::cos(angle) * mount.x + std::sin(angle) * mount.y);
                        CHECK_LT((volley.arrows[i].origin - pivot - fromBow * scale).length(), .001f);
                        CHECK_LT(volley.arrows[i].origin.y + 6.f, wall);
                    }
                }
            }
        }
    }

    TEST_CASE("the stage is on the gate axis, with a separate symmetric wallet below the city")
    {
        const auto sign = kingdom_layout::stagePlaque;
        const auto slots = kingdom_layout::cityWallets();
        CHECK(sign.x == doctest::Approx(kingdom_layout::width * .5f));
        CHECK_LT(sign.y + 30, -kingdom_layout::pivotDepth - 60);
        CHECK_GT(sign.y - 30, -kingdom_layout::depth);
        CHECK(slots[0].getMidX() + slots[1].getMidX() == doctest::Approx(2 * sign.x));
        CHECK(slots[0].getMidY() == doctest::Approx(slots[1].getMidY()));
        CHECK_LT(slots[0].getMaxX(), slots[1].getMinX());
        CHECK_LT(slots[0].getMaxY(), -kingdom_layout::depth);
        CHECK_GT(slots[0].getMinY(), -kingdom_layout::height);
    }

    TEST_CASE("the paired gauges scale together to the left of the centered wave plaque")
    {
        for (const auto& size : {Size(720,1280), Size(360,640), Size(720,1560), Size(768,1024)})
        {
            const Rect view(Vec2(11,17), size);
            const auto hp = battle_hud_layout::meter(view, false);
            const auto mp = battle_hud_layout::meter(view, true);
            CHECK(hp.getMidX() == doctest::Approx(mp.getMidX()));
            CHECK_GT(hp.getMinY(), mp.getMaxY());
            CHECK_LT(hp.getMaxY(), view.getMaxY());
            CHECK_LT(hp.getMaxX(), view.getMidX() - 100 * battle_hud_layout::headerScale(size));
            CHECK(mp.size.height == doctest::Approx(20 * battle_hud_layout::headerScale(size)));
        }
    }

    TEST_CASE("the wall message is centered between the two wallets and clear of the bow")
    {
        for (const auto& size : {Size(720,1280), Size(360,640), Size(720,1560), Size(768,1024)})
        {
            const Rect viewport(Vec2(11,17), size);
            const auto counters = kingdom_layout::wallets(viewport);
            const auto wall = viewport.getMinY() + castle_world_layout::obliqueWallTop(size);
            const auto mount = kingdom_layout::bowPivot(viewport, wall);
            const auto note = kingdom_layout::dispatch(viewport);
            CHECK(note.getMidX() == doctest::Approx(viewport.getMidX()));
            CHECK_GT(note.getMinX(), counters[0].getMaxX());
            CHECK_LT(note.getMaxX(), counters[1].getMinX());
            CHECK_GT(note.getMinY(), viewport.getMinY());
            CHECK_LT(note.getMaxY(), mount.y - 75 * kingdom_layout::wallScale(size));
            CHECK_GT(battle_hud_layout::meterCenter(size), wall);
        }
    }

    TEST_CASE("touch targets stay in one right column below the lesson and clear of the parapet")
    {
        for (const auto& size : {Size(720,1280), Size(360,640), Size(720,1560), Size(768,1024)})
        {
            const Rect viewport(Vec2(11,17), size);
            const auto hint = battle_hud_layout::guidanceCenter(viewport);
            CHECK(hint.x == doctest::Approx(viewport.getMidX()));
            CHECK_GT(hint.y, viewport.getMidY());
            for (const int count : {1, 2, 3, 4})
            {
                const auto first = battle_hud_layout::skillSlot(viewport, 0, count);
                float below = hint.y - 38 * battle_hud_layout::headerScale(size);
                for (int i = 0; i < count; ++i)
                {
                    const auto slot = battle_hud_layout::skillSlot(viewport, i, count);
                    CHECK(slot.getMidX() == doctest::Approx(first.getMidX()));
                    CHECK_GT(slot.getMinX(), viewport.getMidX() + size.width * .30f);
                    CHECK_LT(slot.getMaxX(), viewport.getMaxX());
                    CHECK_LT(slot.getMaxY(), below);
                    CHECK_GT(slot.getMinY(), viewport.getMinY() + castle_world_layout::obliqueWallTop(size));
                    below = slot.getMinY();
                }
            }
        }
    }
}

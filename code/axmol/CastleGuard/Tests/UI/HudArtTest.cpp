#include "UI/HudArt.h"
#include "UI/HudFrames.h"
#include "UI/IconSheet.h"
#include "doctest/doctest.h"

#include <cmath>
#include <string>

TEST_SUITE("HudArt")
{
    TEST_CASE("every hud frame used at runtime is registered with a usable cell")
    {
        for (const char* frame : {HudFrames::DISC, HudFrames::SKILL_RING, HudFrames::SKILL_TICK,
                                  HudFrames::LOCK_BADGE, HudFrames::MAGIC_BOLT})
        {
            INFO(frame);
            const auto* entry = IconSheet::find(frame);
            REQUIRE(entry != nullptr);
            CHECK(entry->half > 0.0f);
            CHECK(entry->reference > 0.0f);
            CHECK(IconSheet::cellWidth(*entry) > 0);
            CHECK(IconSheet::cellHeight(*entry) > 0);
        }
    }

    TEST_CASE("shared hud frames are baked white so they can take any color and opacity")
    {
        for (const char* frame : {HudFrames::DISC, HudFrames::SKILL_RING, HudFrames::SKILL_TICK})
        {
            INFO(frame);
            const auto* entry = IconSheet::find(frame);
            REQUIRE(entry != nullptr);
            CHECK(entry->tinted);
        }
        // 锁角标和魔法弹自带颜色，着色只会弄脏它们。
        CHECK_FALSE(IconSheet::find(HudFrames::LOCK_BADGE)->tinted);
        CHECK_FALSE(IconSheet::find(HudFrames::MAGIC_BOLT)->tinted);
    }

    TEST_CASE("the cooldown tick pivots around the button center, so rotating the tick orbits the button")
    {
        const auto* tick = IconSheet::find(HudFrames::SKILL_TICK);
        REQUIRE(tick != nullptr);
        CHECK(tick->pivot.x == doctest::Approx(0.0f));
        CHECK(tick->pivot.y == doctest::Approx(-HudArt::SKILL_TICK_ORBIT));
        // 刻度在 0.39s 到 0.46s 之间，轨道半径取中点。
        CHECK(HudArt::SKILL_TICK_ORBIT == doctest::Approx(HudArt::SKILL_BUTTON_SIZE * (0.39f + 0.46f) * 0.5f));
    }

    TEST_CASE("the skill ring cell holds the whole outer ring with room for antialiasing")
    {
        const auto* ring = IconSheet::find(HudFrames::SKILL_RING);
        REQUIRE(ring != nullptr);
        const float outer = HudArt::SKILL_BUTTON_SIZE * 0.44f + 2.5f * 0.5f;
        CHECK(ring->half > outer);
    }
}

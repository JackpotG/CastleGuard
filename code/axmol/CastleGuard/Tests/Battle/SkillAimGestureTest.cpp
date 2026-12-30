#include "Battle/SkillAimGesture.h"

#include "doctest/doctest.h"

using Selection = SkillAimGesture::Selection;

TEST_CASE("Only an available spell selects an aim without spending mana or resetting cooldown")
{
    SkillResources resources;
    resources.configure(100, {22, 62, 62, 10}, {10, 16, 16, 5});
    resources.reset(0);
    REQUIRE(resources.spend(1, 1));
    SkillAimGesture aim;
    CHECK_FALSE(aim.begin(4));
    CHECK(aim.select(-1, true, resources, 1) == Selection::Unavailable);
    CHECK(aim.select(SkillResources::COUNT, true, resources, 1) == Selection::Unavailable);
    CHECK(aim.select(0, false, resources, 1) == Selection::Unavailable);
    CHECK(aim.select(1, true, resources, 1) == Selection::CoolingDown);
    CHECK(aim.select(2, true, resources, 1) == Selection::NotEnoughMana);
    CHECK_FALSE(aim.active());
    CHECK(aim.select(2, true, resources, .5f) == Selection::Selected);
    CHECK(aim.slot() == 2);
    CHECK(aim.select(2, true, resources, .5f) == Selection::Cancelled);
    CHECK_FALSE(aim.active());
    CHECK(resources.mana() == 38);
    CHECK(resources.cooldownRemaining(1) == 16);
    CHECK(resources.cooldownRemaining(2) == 0);
}

TEST_CASE("Rejected taps and unrelated fingers leave the first spell drag intact")
{
    SkillResources resources;
    resources.reset(0);
    REQUIRE(resources.spend(1, 1));
    SkillAimGesture aim;
    REQUIRE(aim.select(0, true, resources, 1) == Selection::Selected);
    REQUIRE(aim.begin(0));
    CHECK_FALSE(aim.begin(1));
    CHECK(aim.select(1, true, resources, 1) == Selection::CoolingDown);
    CHECK(aim.select(2, true, resources, 3) == Selection::NotEnoughMana);
    CHECK(aim.select(3, false, resources, 1) == Selection::Unavailable);
    CHECK_FALSE(aim.tracks(1));
    CHECK_FALSE(aim.end(1));
    CHECK(aim.tracks(0));
    CHECK(aim.slot() == 0);
    CHECK(aim.end(0));
    CHECK_FALSE(aim.end(0));
    // 松在城墙或系统取消拖动时可重新选点，无需重新选法术。
    CHECK(aim.active());
    CHECK(aim.begin(2));
    CHECK(aim.end(2));
}

TEST_CASE("Reselect, cancel and pause detach the old touch from the next spell")
{
    SkillResources resources;
    SkillAimGesture aim;
    REQUIRE(aim.select(0, true, resources, 1) == Selection::Selected);
    REQUIRE(aim.begin(3));
    CHECK(aim.select(1, true, resources, 1) == Selection::Selected);
    CHECK_FALSE(aim.end(3));
    REQUIRE(aim.begin(4));
    CHECK(aim.select(1, true, resources, 1) == Selection::Cancelled);
    CHECK_FALSE(aim.end(4));
    REQUIRE(aim.select(0, true, resources, 1) == Selection::Selected);
    REQUIRE(aim.begin(5));
    aim.reset();
    CHECK_FALSE(aim.active());
    CHECK_FALSE(aim.end(5));
    CHECK_FALSE(aim.begin(5));
    CHECK(resources.mana() == resources.maximumMana());
}

#include "Scene/BattlefieldArt.h"
#include "Scene/GroundDepth.h"
#include "Scene/WallSupplyArt.h"
#include "UI/IconSheet.h"
#include "doctest/doctest.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <utility>

TEST_SUITE("BattlefieldArt")
{
    TEST_CASE("ground props and supply crates are registered in the atlas")
    {
        for (const char* frame : {battlefield_art::FRAME_TREE, battlefield_art::FRAME_ROCK, battlefield_art::FRAME_TUFT,
                                  battlefield_art::FRAME_DEAD_TREE, battlefield_art::FRAME_DRY_TREE,
                                  battlefield_art::FRAME_BOULDER, battlefield_art::FRAME_BONES,
                                  battlefield_art::FRAME_SCORCH, battlefield_art::FRAME_DRY_TUFT,
                                  battlefield_art::FRAME_WAR_BANNER, wall_supply_art::FRAME_COINS,
                                  wall_supply_art::FRAME_CRYSTALS})
        {
            INFO(frame);
            const auto* entry = IconSheet::find(frame);
            REQUIRE(entry != nullptr);
            CHECK(entry->half > 0.0f);
            CHECK(entry->reference > 0.0f);
        }
        CHECK(IconSheet::find(battlefield_art::FRAME_TREE)->reference == doctest::Approx(battlefield_art::TREE_REFERENCE));
        CHECK(IconSheet::find(battlefield_art::FRAME_ROCK)->reference == doctest::Approx(battlefield_art::ROCK_REFERENCE));
        CHECK(IconSheet::find(battlefield_art::FRAME_TUFT)->reference == doctest::Approx(battlefield_art::TUFT_REFERENCE));
        CHECK(IconSheet::find(battlefield_art::FRAME_DEAD_TREE)->reference == doctest::Approx(battlefield_art::DEAD_TREE_REFERENCE));
        CHECK(IconSheet::find(battlefield_art::FRAME_WAR_BANNER)->reference == doctest::Approx(battlefield_art::WAR_BANNER_REFERENCE));
    }

    TEST_CASE("the old green props stay registered on the game page, the wilderness props live on the field page")
    {
        for (const char* frame : {battlefield_art::FRAME_TREE, battlefield_art::FRAME_ROCK, battlefield_art::FRAME_TUFT})
        {
            INFO(frame);
            CHECK(IconSheet::find(frame)->page == IconSheet::PAGE_GAME);
        }
        for (const char* frame : {battlefield_art::FRAME_DEAD_TREE, battlefield_art::FRAME_DRY_TREE,
                                  battlefield_art::FRAME_BOULDER, battlefield_art::FRAME_BONES,
                                  battlefield_art::FRAME_SCORCH, battlefield_art::FRAME_DRY_TUFT,
                                  battlefield_art::FRAME_WAR_BANNER})
        {
            INFO(frame);
            CHECK(IconSheet::find(frame)->page == IconSheet::PAGE_FIELD);
        }
    }

    TEST_CASE("the wilderness placement table, all inside the field, with no lush green tree or tuft")
    {
        const ax::Vec2 origin(0.0f, 0.0f);
        const ax::Size field(720.0f, 1280.0f);
        const float wallTop = 270.0f;
        std::map<std::string, int> counts;
        for (const auto& prop : battlefield_art::props(origin, field, wallTop))
        {
            ++counts[prop.frame];
            INFO(prop.frame);
            CHECK(prop.position.x >= origin.x);
            CHECK(prop.position.x <= origin.x + field.width);
            CHECK(prop.position.y >= wallTop);
            CHECK(prop.position.y <= origin.y + field.height);
            CHECK(prop.size > 0.0f);
        }
        CHECK(counts[battlefield_art::FRAME_SCORCH] == 5);
        CHECK(counts[battlefield_art::FRAME_BONES] == 3);
        CHECK(counts[battlefield_art::FRAME_DRY_TUFT] == 9);
        CHECK(counts[battlefield_art::FRAME_BOULDER] == 3);
        CHECK(counts[battlefield_art::FRAME_DEAD_TREE] == 4);
        CHECK(counts[battlefield_art::FRAME_DRY_TREE] == 3);
        CHECK(counts[battlefield_art::FRAME_WAR_BANNER] == 2);
        CHECK(counts[battlefield_art::FRAME_ROCK] == 8);
        CHECK(counts[battlefield_art::FRAME_TREE] == 0);
        CHECK(counts[battlefield_art::FRAME_TUFT] == 0);
    }

    TEST_CASE("props are listed field page first and game page last, so the batch breaks once")
    {
        const auto props = battlefield_art::props({0, 0}, {720.0f, 1280.0f}, 270.0f);
        bool seenGamePage = false;
        for (const auto& prop : props)
        {
            INFO(prop.frame);
            const bool gamePage = IconSheet::find(prop.frame)->page == IconSheet::PAGE_GAME;
            if (gamePage) seenGamePage = true;
            else CHECK_FALSE(seenGamePage);  // 游戏页的帧一旦出现，后面不能再出现战场页的帧
        }
        CHECK(seenGamePage);
    }

    TEST_CASE("no wilderness prop stands on the road, which is at least 0.12 of the width either side of centre near the wall")
    {
        const ax::Vec2 origin(0.0f, 0.0f);
        const ax::Size field(720.0f, 1280.0f);
        const float wallTop = 270.0f;
        for (const auto& prop : battlefield_art::props(origin, field, wallTop))
        {
            const std::string frame = prop.frame;
            if (frame == battlefield_art::FRAME_SCORCH || frame == battlefield_art::FRAME_ROCK ||
                frame == battlefield_art::FRAME_DRY_TUFT || frame == battlefield_art::FRAME_BONES)
                continue;  // 贴地的小件允许压在路边
            INFO(frame);
            // 树、巨石、战旗都立在路外。路在底部是中心两侧 0.14 宽，向远处收窄到 0.065。
            CHECK(std::abs(prop.position.x - 360.0f) > 720.0f * 0.12f);
        }
    }

    TEST_CASE("prop sizes follow the field width, so a narrower screen gets proportionally smaller props")
    {
        const auto wide = battlefield_art::props({0, 0}, {720.0f, 1280.0f}, 270.0f);
        const auto narrow = battlefield_art::props({0, 0}, {360.0f, 1280.0f}, 270.0f);
        REQUIRE(wide.size() == narrow.size());
        for (size_t index = 0; index < wide.size(); ++index)
            CHECK(narrow[index].size == doctest::Approx(wide[index].size * 0.5f));
    }

    TEST_CASE("the band depth rule shrinks steadily from the wall to the far bank and never grows or goes negative")
    {
        CHECK(ground_depth::bandScale(0.0f) == doctest::Approx(1.0f));
        CHECK(ground_depth::bandScale(1.0f) == doctest::Approx(ground_depth::BAND_FAR_SCALE));
        CHECK(ground_depth::scaleAt(1.0f, 0.5f) == doctest::Approx(0.5f));
        float previous = 2.0f;
        for (float t = -0.5f; t <= 1.5f; t += 0.05f)
        {
            const float scale = ground_depth::bandScale(t);
            CHECK(scale <= previous + 1e-6f);
            CHECK(scale <= 1.0f);
            CHECK(scale >= ground_depth::BAND_FAR_SCALE);
            previous = scale;
        }
    }

    TEST_CASE("the hand-authored prop scales already shrink toward the far end, in the same direction as the band rule")
    {
        // 摆放表里每类装饰的倍率随深度手工递减：远端（y 在后半）的同类装饰平均比近端的小。
        const float wallTop = 270.0f, depth = 1280.0f - wallTop;
        const auto props = battlefield_art::props({0, 0}, {720.0f, 1280.0f}, wallTop);
        std::map<std::string, std::pair<float, int>> nearSum, farSum;
        for (const auto& prop : props)
        {
            const bool inFarHalf = (prop.position.y - wallTop) / depth > 0.5f;
            auto& entry = inFarHalf ? farSum[prop.frame] : nearSum[prop.frame];
            entry.first += prop.size;
            ++entry.second;
        }
        int compared = 0;
        for (const auto& entry : nearSum)
        {
            const auto farEntry = farSum.find(entry.first);
            if (farEntry == farSum.end()) continue;
            INFO(entry.first);
            CHECK(farEntry->second.first / farEntry->second.second <= entry.second.first / entry.second.second);
            ++compared;
        }
        CHECK(compared >= 3);
    }

    TEST_CASE("a supply crate fits the design rectangle the runtime stretches it to")
    {
        // 运行时箱子宽度取 88 与屏宽 12.5% 的较小者，所以设计宽度 88 就是最大宽度。
        CHECK(wall_supply_art::DESIGN_WIDTH == doctest::Approx(88.0f));
        CHECK(wall_supply_art::DESIGN_HEIGHT == doctest::Approx(34.0f));
        const auto* crate = IconSheet::find(wall_supply_art::FRAME_COINS);
        REQUIRE(crate != nullptr);
        CHECK(crate->halfX > wall_supply_art::DESIGN_WIDTH * 0.5f);
    }
}

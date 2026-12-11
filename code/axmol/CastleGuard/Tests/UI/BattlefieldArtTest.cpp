#include "Scene/BattlefieldArt.h"
#include "Scene/WallSupplyArt.h"
#include "UI/IconSheet.h"
#include "doctest/doctest.h"

#include <algorithm>
#include <map>
#include <string>

TEST_SUITE("BattlefieldArt")
{
    TEST_CASE("ground props and supply crates are registered in the atlas")
    {
        for (const char* frame : {battlefield_art::FRAME_TREE, battlefield_art::FRAME_ROCK, battlefield_art::FRAME_TUFT,
                                  wall_supply_art::FRAME_COINS, wall_supply_art::FRAME_CRYSTALS})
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
    }

    TEST_CASE("the placement table keeps the original 6 trees, 8 rocks and 9 tufts, all inside the field")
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
        CHECK(counts[battlefield_art::FRAME_TREE] == 6);
        CHECK(counts[battlefield_art::FRAME_ROCK] == 8);
        CHECK(counts[battlefield_art::FRAME_TUFT] == 9);
    }

    TEST_CASE("prop sizes follow the field width, so a narrower screen gets proportionally smaller props")
    {
        const auto wide = battlefield_art::props({0, 0}, {720.0f, 1280.0f}, 270.0f);
        const auto narrow = battlefield_art::props({0, 0}, {360.0f, 1280.0f}, 270.0f);
        REQUIRE(wide.size() == narrow.size());
        for (size_t index = 0; index < wide.size(); ++index)
            CHECK(narrow[index].size == doctest::Approx(wide[index].size * 0.5f));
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

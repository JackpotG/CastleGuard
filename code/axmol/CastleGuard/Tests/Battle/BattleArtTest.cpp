#include "Battle/BattleArt.h"
#include "Battle/MonsterGuard.h"
#include "Battle/BattleFrames.h"
#include "UI/IconSheet.h"
#include "doctest/doctest.h"

#include <cmath>
#include <set>
#include <string>

TEST_SUITE("BattleArt")
{
    TEST_CASE("every monster type has a registered frame, including its actual guard states")
    {
        for (int index = 0; index < static_cast<int>(MonsterType::Count); ++index)
        {
            const auto type = static_cast<MonsterType>(index);
            const auto frame = BattleFrames::monster(type);
            INFO(frame);
            CHECK(IconSheet::find(frame) != nullptr);
            CHECK((IconSheet::find(BattleFrames::monster(type, true)) != nullptr) == (MonsterGuard::kindOf(type) != MonsterGuard::Kind::None));
        }
    }

    TEST_CASE("every elite affix has its own mark frame registered with the monster mark cell")
    {
        std::set<std::string> frames;
        for (std::size_t index = 1; index < ELITE_AFFIX_COUNT; ++index)
        {
            const auto affix = static_cast<EliteAffix>(index);
            const auto frame = BattleFrames::affixMark(affix);
            INFO(frame);
            REQUIRE(IconSheet::find(frame) != nullptr);
            CHECK(frames.insert(frame).second);
            const auto* entry = IconSheet::find(frame);
            const auto* slow = IconSheet::find(BattleFrames::MARK_SLOW);
            REQUIRE(slow != nullptr);
            // 与怪物身上的其他状态标记同一套格子、参考半径和脚底枢轴，叠上去位置才对得上。
            CHECK(entry->half == doctest::Approx(slow->half));
            CHECK(entry->reference == doctest::Approx(BattleArt::MONSTER_REFERENCE));
            CHECK(entry->pivot.y == doctest::Approx(slow->pivot.y));
        }
        CHECK_EQ(frames.size(), ELITE_AFFIX_COUNT - 1);
        CHECK(IconSheet::find(BattleFrames::affixMark(EliteAffix::None)) == nullptr);
    }

    TEST_CASE("every battle frame name used at runtime is registered with a usable cell")
    {
        for (const char* frame : {BattleFrames::MARK_SLOW, BattleFrames::MARK_STUN, BattleFrames::MARK_WINDUP,
                                  BattleFrames::BOW, BattleFrames::ARROW, BattleFrames::ENEMY_BOLT,
                                  BattleFrames::FIREBALL, BattleFrames::FX_DISC, BattleFrames::FX_RING_SMALL,
                                  BattleFrames::FX_RING_MEDIUM, BattleFrames::FX_RING_LARGE,
                                  BattleFrames::FX_LIGHTNING, BattleFrames::FX_STREAK})
        {
            INFO(frame);
            const auto* entry = IconSheet::find(frame);
            REQUIRE(entry != nullptr);
            // 枢轴点（脚底、落点等）必须落在格子里，否则精灵的锚点会跑到图外
            CHECK(std::abs(entry->pivot.x) < entry->half);
            CHECK(std::abs(entry->pivot.y) < entry->half);
            CHECK(IconSheet::bakeScale(*entry) > 0.0f);
        }
    }

    TEST_CASE("all monster skins and guard states use the same un-tinted cell and foot pivot")
    {
        const auto checkSkin = [](const std::string& name) {
            INFO(name);
            const auto* entry = IconSheet::find(name);
            REQUIRE(entry != nullptr);
            CHECK(entry->page == IconSheet::PAGE_MONSTERS);
            CHECK_FALSE(entry->tinted);
            CHECK(static_cast<bool>(entry->draw));
            CHECK(IconSheet::cellWidth(*entry) == 320);
            CHECK(IconSheet::cellHeight(*entry) == 320);
            CHECK(entry->reference == doctest::Approx(BattleArt::MONSTER_REFERENCE));
            CHECK(entry->pivot.x == doctest::Approx(0.0f));
            CHECK(entry->pivot.y == doctest::Approx(-BattleArt::MONSTER_REFERENCE));
        };

        for (int index = 0; index < static_cast<int>(MonsterType::Count); ++index)
            checkSkin(BattleFrames::monster(static_cast<MonsterType>(index)));
        for (auto type : {MonsterType::Aegis, MonsterType::Buckler, MonsterType::Shield})
            checkSkin(BattleFrames::monster(type, true));
        checkSkin(BattleFrames::BUCKLER_CRACKED);
    }

    TEST_CASE("ring frames are chosen by radius and scaled around their baked radius")
    {
        CHECK(std::string(BattleArt::ringFrameFor(20.0f)) == BattleFrames::FX_RING_SMALL);
        CHECK(std::string(BattleArt::ringFrameFor(60.0f)) == BattleFrames::FX_RING_MEDIUM);
        CHECK(std::string(BattleArt::ringFrameFor(110.0f)) == BattleFrames::FX_RING_LARGE);
        for (const float radius : {10.0f, 44.0f, 45.0f, 84.0f, 85.0f, 200.0f})
        {
            const auto* entry = IconSheet::find(BattleArt::ringFrameFor(radius));
            REQUIRE(entry != nullptr);
            // 选档与烘焙半径一致：IconView 按 radius / reference 缩放，reference 必须就是该档的烘焙半径
            CHECK(entry->reference == doctest::Approx(BattleArt::ringReferenceFor(radius)));
        }
    }
}

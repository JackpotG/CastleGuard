#include "Battle/MonsterCatalog.h"

#include "doctest/doctest.h"

#include <string>

namespace
{
MonsterCatalog::Sighting sighting(MonsterType type, int stage, const char* place)
{
    return {type, stage, place};
}
}  // namespace

TEST_SUITE("CodexLines")
{
    TEST_CASE("an unseen monster shows nothing at all")
    {
        const auto lines = MonsterCatalog::lines(CodexState::Unseen, sighting(MonsterType::Ghost, 21, "雾林"));
        CHECK_FALSE(lines.portrait);
        CHECK_FALSE(lines.collected);
        CHECK(lines.name.empty());
        CHECK(lines.first.empty());
        CHECK(lines.tactic.empty());
        CHECK(lines.note.empty());
    }

    TEST_CASE("a monster seen only in a lost run shows its look and question marks for everything else")
    {
        const auto lines = MonsterCatalog::lines(CodexState::Seen, sighting(MonsterType::Ghost, 21, "雾林"));
        CHECK(lines.portrait);
        CHECK_FALSE(lines.collected);
        CHECK_EQ(lines.name, "？？？");
        CHECK_EQ(lines.tactic, "？");
        CHECK_EQ(lines.note, "？");
        CHECK(lines.first.find("？") != std::string::npos);
        // 真名、战法、见闻、关号和地名一个字都不能漏出来。
        const auto real = monsterEntry(MonsterType::Ghost);
        for (const auto* text : {real.name, real.tactic, real.note})
            for (const auto& shown : {lines.name, lines.first, lines.tactic, lines.note})
                CHECK(shown.find(text) == std::string::npos);
        CHECK(lines.first.find("21") == std::string::npos);
        CHECK(lines.first.find("雾林") == std::string::npos);
    }

    TEST_CASE("a collected monster shows the full record from the codex")
    {
        const auto info = monsterEntry(MonsterType::Buckler);
        const auto lines = MonsterCatalog::lines(CodexState::Collected, sighting(MonsterType::Buckler, 13, "裂谷"));
        CHECK(lines.portrait);
        CHECK(lines.collected);
        CHECK_EQ(lines.name, info.name);
        CHECK_EQ(lines.tactic, info.tactic);
        CHECK_EQ(lines.note, info.note);
        CHECK_EQ(lines.first, "初遇  ·  第 13 关  裂谷");
        const auto unplaced = MonsterCatalog::lines(CodexState::Collected, sighting(MonsterType::Buckler, 0, ""));
        CHECK_EQ(unplaced.first, "初遇地点待考");
    }

    TEST_CASE("the lesson shows the buckler in full without touching anyone else")
    {
        for (const auto actual : {CodexState::Unseen, CodexState::Seen, CodexState::Collected})
        {
            CHECK(shownState(actual, MonsterType::Buckler, true) == CodexState::Collected);
            CHECK(shownState(actual, MonsterType::Buckler, false) == actual);
            CHECK(shownState(actual, MonsterType::Ghost, true) == actual);
            CHECK(shownState(actual, MonsterType::Normal, true) == actual);
        }
    }
}

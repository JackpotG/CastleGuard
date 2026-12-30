#include "Campaign/CampaignConfig.h"
#include "Battle/MonsterBalance.h"

#include "axmol.h"
#include "doctest/doctest.h"

#include <array>

TEST_SUITE("CampaignConfig")
{
    TEST_CASE("campaign keeps one hundred stable hand-made stages with relief and challenge waves")
    {
        CampaignConfig campaign;
        std::string error;
        const auto json = ax::FileUtils::getInstance()->getStringFromFile("config/waves.json");
        REQUIRE(campaign.loadFromJson(json, &error));
        REQUIRE_GE(campaign.levels().size(), 100);
        REQUIRE_GE(campaign.chapters().size(), 2);
        CHECK_EQ(campaign.chapters()[0].id, "c1");
        CHECK_EQ(campaign.chapters()[1].id, "c2");
        MonsterBalance balance;
        REQUIRE(balance.loadFromJson(ax::FileUtils::getInstance()->getStringFromFile("config/monsters.json")));
        const std::array<int, 10> earlyCounts = {11, 7, 10, 7, 20, 6, 10, 13, 9, 32};
        float previousHealth = 0;
        for (size_t i = 0; i < 100; ++i)
        {
            const auto& level = campaign.levels()[i];
            const int stage = static_cast<int>(i) + 1;
            INFO(stage);
            const int originalStage = static_cast<int>(i / 10 * 5 + i % 5) + 1;
            const auto originalId = legacyLevelId(originalStage);
            CHECK_EQ(level.id, i % 10 < 5 ? originalId : "stretch-" + originalId);
            CHECK_EQ(level.chapterId, i < 50 ? "c1" : "c2");
            CHECK(level.locked);
            CHECK(level.presence == (stage <= 5 ? Attendance::Tutorial : stage % 25 == 0 ? Attendance::Boss : Attendance::Free));
            if (stage >= 2 && stage <= 5)
                CHECK_EQ(balance.parametersForLevel(MonsterType::Normal, &level, 1).coinDrop, 2);
            if (stage <= 5)
                for (const auto& wave : level.waves)
                    for (const auto& group : wave.groups)
                    {
                        CHECK_EQ(group.from, "spawn");
                        CHECK_GE(group.lane, 0);
                        for (int k = 0; k < group.count; ++k)
                            CHECK_EQ(group.monsterTypeAt(k), MonsterType::Normal);
                    }
            const bool bossStage = stage % 25 == 0;
            const bool resourceHorde = stage % 5 == 0 && !bossStage;
            if (resourceHorde)
            {
                const int expected = stage == 5 ? 20 : stage <= 20 ? 24 + 4 * (stage / 5) :
                    stage <= 50 ? 40 : stage <= 75 ? 44 : 48;
                CHECK_EQ(level.configuredEnemyCount(), expected);
            }
            else
                CHECK_LE(level.configuredEnemyCount(), 20);
            if (i < earlyCounts.size())
                CHECK_EQ(level.configuredEnemyCount(), earlyCounts[i]);

            bool hasBoss = false;
            float totalHealth = 0;
            for (const auto& wave : level.waves)
                for (const auto& group : wave.groups)
                    for (int spawnIndex = 0; spawnIndex < group.count; ++spawnIndex)
                    {
                        const auto type = group.monsterTypeAt(static_cast<size_t>(spawnIndex));
                        hasBoss |= type == MonsterType::Boss;
                        if (resourceHorde)
                            CHECK((type == MonsterType::Normal || type == MonsterType::Fast));
                        totalHealth += balance.parametersForLevel(type, &level, 20).maxHp;
                    }
            CHECK_EQ(hasBoss, bossStage);
            if (i > 0 && (stage % 5 == 1 || stage % 5 == 4))
                CHECK_LT(totalHealth, previousHealth);
            previousHealth = totalHealth;
        }
        CHECK_EQ(balance.parametersForLevel(MonsterType::Normal, &campaign.levels().front(), 20).maxHp, 17);
    }

    TEST_CASE("generated chapters extend the campaign to the full schedule and stay loadable")
    {
        CampaignConfig campaign;
        std::string error;
        REQUIRE(campaign.loadFromJson(ax::FileUtils::getInstance()->getStringFromFile("config/waves.json"), &error));
        MonsterBalance balance;
        REQUIRE(balance.loadFromJson(ax::FileUtils::getInstance()->getStringFromFile("config/monsters.json")));
        // 第 101 关起由 tools/config-editor 的生成器烘焙：每章 50 关，第 101 关起每十关一个 Boss。
        REQUIRE_EQ(campaign.levels().size(), 500);
        REQUIRE_EQ(campaign.chapters().size(), 10);
        const float defaultBossHealth = balance.parametersForLevel(MonsterType::Boss, &campaign.levels().front(), 20).maxHp;
        float firstBossHealth = 0.0f, lastBossHealth = 0.0f;
        for (size_t i = 100; i < campaign.levels().size(); ++i)
        {
            const auto& level = campaign.levels()[i];
            const int stage = static_cast<int>(i) + 1;
            const int chapter = 3 + (stage - 101) / 50;
            const int slot = (stage - 101) % 50 + 1;
            INFO(stage);
            CHECK_EQ(level.chapterId, "c" + std::to_string(chapter));
            CHECK_EQ(level.id, "c" + std::to_string(chapter) + "-" + (slot < 10 ? "00" : "0") + std::to_string(slot));
            const bool bossStage = stage % 10 == 0;
            const bool resourceHorde = stage % 5 == 0 && !bossStage;
            bool hasBoss = false;
            for (const auto& wave : level.waves)
                for (const auto& group : wave.groups)
                {
                    if (group.pattern == SpawnPattern::Row) CHECK_LE(group.count, FORMATION_LANE_COUNT);
                    for (int spawnIndex = 0; spawnIndex < group.count; ++spawnIndex)
                    {
                        const auto type = group.monsterTypeAt(static_cast<size_t>(spawnIndex));
                        hasBoss |= type == MonsterType::Boss;
                        if (resourceHorde) CHECK((type == MonsterType::Normal || type == MonsterType::Fast));
                        const float health = balance.parametersForLevel(type, &level, 20).maxHp;
                        CHECK_GE(health, 1.0f);
                        CHECK_LE(health, 99999.0f);
                        if (type == MonsterType::Boss && firstBossHealth == 0.0f) firstBossHealth = health;
                        if (type == MonsterType::Boss) lastBossHealth = health;
                    }
                }
            CHECK_EQ(hasBoss, bossStage);
            CHECK_EQ(level.waves.size(), resourceHorde ? 4u : bossStage ? 3u : level.waves.size());
            CHECK_EQ(level.clearCrystals, bossStage ? 5 : resourceHorde ? 4 : 3);
        }
        // Boss 生命随关数缓慢上升，且高于闯关默认值。
        CHECK_GT(firstBossHealth, defaultBossHealth);
        CHECK_GT(lastBossHealth, firstBossHealth);
    }

    TEST_CASE("v2 validates chapter references and unique stable ids atomically")
    {
        const std::string wave = R"("name":"测试","clearCrystals":1,"waves":[{"name":"波","groups":[{"type":"normal","count":1}]}])";
        const auto level = [&](const std::string& id, const std::string& chapter) {
            return "{\"id\":\"" + id + "\",\"chapter\":\"" + chapter + "\"," + wave + "}";
        };
        const auto document = [&](const std::string& levels) {
            return R"({"version":2,"chapters":[{"id":"a","name":"一"},{"id":"b","name":"二"}],"levels":[)" + levels + "]}";
        };
        CampaignConfig campaign;
        std::string error;
        REQUIRE(campaign.loadFromJson(document(level("second", "b") + "," + level("first", "a")), &error));
        CHECK(campaign.levelIds() == std::vector<std::string>{"second", "first"});
        CHECK_FALSE(campaign.loadFromJson(document(level("same", "a") + "," + level("same", "b")), &error));
        CHECK_FALSE(campaign.loadFromJson(document(level("unknown", "missing")), &error));
        CHECK_FALSE(campaign.loadFromJson(document("{" + wave + "}"), &error));
        CHECK_FALSE(campaign.loadFromJson(document(level("", "a")), &error));
        CHECK_FALSE(campaign.loadFromJson(document(level("invalid id", "a")), &error));
        CHECK(campaign.levelIds() == std::vector<std::string>{"second", "first"});
        CHECK_FALSE(campaign.loadFromJson(R"({"version":2,"chapters":[{"id":"a","name":"一"},{"id":"a","name":"二"}],"levels":[]})", &error));
        REQUIRE(campaign.loadFromJson("{\"levels\":[{" + wave + "}]}", &error));
        CHECK_EQ(campaign.levels()[0].id, "c1-01");
        CHECK_EQ(campaign.levels()[0].chapterId, "c1");
        CHECK(campaign.levels()[0].locked);
    }

    TEST_CASE("campaign stages include continuous columns and simultaneous rows")
    {
        CampaignConfig campaign;
        std::string error;
        const auto json = ax::FileUtils::getInstance()->getStringFromFile("config/waves.json");
        REQUIRE(campaign.loadFromJson(json, &error));
        CHECK_EQ(campaign.levels()[0].waves[1].groups[0].pattern, SpawnPattern::Column);
        CHECK_EQ(campaign.levels()[1].waves[1].groups[1].pattern, SpawnPattern::Row);
        CHECK_EQ(campaign.levels()[3].waves[1].groups[0].pattern, SpawnPattern::Row);

        const auto& mixedColumn = campaign.levels()[10].waves[2].groups[0];
        CHECK_EQ(mixedColumn.pattern, SpawnPattern::Column);
        REQUIRE_EQ(mixedColumn.count, 2);
        CHECK_EQ(mixedColumn.monsterTypeAt(0), MonsterType::Normal);
        CHECK_EQ(mixedColumn.monsterTypeAt(1), MonsterType::Fast);
        CHECK_EQ(mixedColumn.monsterTypeAt(3), MonsterType::Fast);

        const auto& mixedRow = campaign.levels()[11].waves[1].groups[1];
        CHECK_EQ(mixedRow.pattern, SpawnPattern::Row);
        REQUIRE_EQ(mixedRow.count, 2);
        CHECK_EQ(mixedRow.monsterTypeAt(0), MonsterType::Fast);
        CHECK_EQ(mixedRow.monsterTypeAt(1), MonsterType::Ranged);
        CHECK(mixedRow.useConfiguredSpeed);
        CHECK_EQ(mixedRow.configuredSpeed, doctest::Approx(70.0f));
        CHECK_FALSE(campaign.levels()[0].waves[0].groups[0].useConfiguredSpeed);
    }

    TEST_CASE("first two targets use adjacent central lanes, flanks wait until stage fourteen")
    {
        CampaignConfig campaign;
        REQUIRE(campaign.loadFromJson(ax::FileUtils::getInstance()->getStringFromFile("config/waves.json")));
        const auto& levels = campaign.levels();
        REQUIRE_GE(levels.size(), 14);
        const auto& targets = levels.front().waves.front().groups;
        REQUIRE_GE(targets.size(), 2);
        CHECK_EQ(targets[0].lane, 5);
        CHECK_EQ(targets[1].lane, 6);
        CHECK_GE(targets[1].delay, 3);
        for (int i = 0; i < 13; ++i)
            for (const auto& wave : levels[i].waves)
                for (const auto& group : wave.groups) CHECK_EQ(group.from, "spawn");
        const auto& flank = levels[13].waves.front().groups;
        REQUIRE_EQ(flank.size(), 1);
        CHECK_EQ(flank[0].from, "left");
        CHECK_EQ(flank[0].count, 1);
        CHECK_EQ(flank[0].type, MonsterType::Fast);
        CHECK_EQ(levels[13].waves[1].groups[1].from, "right");
    }

    TEST_CASE("endless retains the pre-tutorial thirteen-wave cycle")
    {
        CampaignConfig endless;
        REQUIRE(endless.loadFromJson(ax::FileUtils::getInstance()->getStringFromFile("config/endless-waves.json")));
        REQUIRE_EQ(endless.levels().size(), 1);
        const auto& level = endless.levels().front();
        REQUIRE_EQ(level.waves.size(), 13);
        CHECK_EQ(level.configuredEnemyCount(), 66);
        CHECK_EQ(level.waves[2].groups[0].from, "left");
        CHECK_EQ(level.waves[7].groups[0].type, MonsterType::Flyer);
    }

    TEST_CASE("core battle keeps the committed twelve-wave baseline")
    {
        CampaignConfig core;
        std::string error;
        const auto json = ax::FileUtils::getInstance()->getStringFromFile("config/core-waves.json");

        REQUIRE(core.loadFromJson(json, &error));
        REQUIRE_EQ(core.levels().size(), 1);
        CHECK_EQ(core.levels().front().waves.size(), 12);
        CHECK_EQ(core.levels().front().configuredEnemyCount(), 163);
        CHECK_EQ(core.levels().front().clearCrystals, 0);
    }

    TEST_CASE("level monster overrides use absolute values and old scaling fields are ignored")
    {
        const std::string prefix = R"({"levels":[{"name":"test","clearCrystals":0,)";
        const std::string suffix = R"("waves":[{"name":"wave","groups":[{"type":"normal","count":1}]}]}]})";
        CampaignConfig campaign;
        REQUIRE(campaign.loadFromJson(prefix + R"("monsterOverrides":{"boss":{"maxHp":800,"actionPower":9,"coinDrop":25,"speedMultiplier":1.2,"attackRange":670.5},"normal":{"maxHp":14,"attackRange":0}},)" + suffix));
        const auto& level = campaign.levels().front();
        CHECK_EQ(*level.monsterOverrides.at(MonsterType::Boss).maxHp, 800);
        CHECK_EQ(*level.monsterOverrides.at(MonsterType::Boss).coinDrop, 25);
        CHECK_EQ(*level.monsterOverrides.at(MonsterType::Normal).maxHp, 14);
        CHECK_EQ(*level.monsterOverrides.at(MonsterType::Normal).attackRange, 0);
        CHECK_EQ(*level.monsterOverrides.at(MonsterType::Boss).attackRange, 670.5f);
        CHECK_FALSE(campaign.loadFromJson(prefix + R"("monsterOverrides":{"boss":{"attackRange":-1}},)" + suffix));
        CHECK_FALSE(campaign.loadFromJson(prefix + R"("monsterOverrides":{"boss":{"attackRange":2001}},)" + suffix));
        CHECK_FALSE(campaign.loadFromJson(prefix + R"("monsterOverrides":{"boss":{"maxHp":0}},)" + suffix));
        CHECK_FALSE(campaign.loadFromJson(prefix + R"("monsterOverrides":{"unknown":{"maxHp":20}},)" + suffix));
        CHECK_FALSE(campaign.loadFromJson(prefix + R"("monsterOverrides":{"boss":{"coinDrop":2.5}},)" + suffix));
        REQUIRE(campaign.loadFromJson(prefix + R"("healthMultiplier":1.5,"bossHealthMultiplier":0.4,)" + suffix));
        CHECK(campaign.levels().front().monsterOverrides.empty());
    }

    TEST_CASE("formation must be known and enter through the main spawn line")
    {
        CampaignConfig campaign;
        std::string error;
        const std::string invalid = R"({"levels":[{"name":"broken","waves":[{"name":"wave","groups":[{"type":"normal","count":2,"formation":"diagonal"}]}]}]})";
        CHECK_FALSE(campaign.loadFromJson(invalid, &error));
        CHECK_FALSE(error.empty());

        error.clear();
        const std::string flank = R"({"levels":[{"name":"broken","waves":[{"name":"wave","groups":[{"type":"normal","count":2,"from":"left","formation":"row"}]}]}]})";
        CHECK_FALSE(campaign.loadFromJson(flank, &error));
        CHECK_FALSE(error.empty());

        error.clear();
        const std::string oversized = R"({"levels":[{"name":"broken","clearCrystals":1,"waves":[{"name":"wave","groups":[{"types":["normal","normal","normal","normal","normal","normal","normal","normal","normal","normal","normal","normal","normal"],"formation":"row"}]}]}]})";
        CHECK_FALSE(campaign.loadFromJson(oversized, &error));
        CHECK_EQ(error, "row formation must fit within the available lanes");

        error.clear();
        const std::string overflowingLane = R"({"levels":[{"name":"broken","clearCrystals":1,"waves":[{"name":"wave","groups":[{"types":["normal","fast"],"lane":11,"formation":"row"}]}]}]})";
        CHECK_FALSE(campaign.loadFromJson(overflowingLane, &error));
        CHECK_EQ(error, "row formation must fit within the available lanes");
    }

    TEST_CASE("invalid group data rejects the whole campaign")
    {
        CampaignConfig campaign;
        std::string error;
        const std::string json = R"({
          "levels": [{
            "name": "broken", "clearCrystals": 1,
            "waves": [{"name": "wave", "groups": [{"type": "unknown", "count": 1}]}]
          }]
        })";

        CHECK_FALSE(campaign.loadFromJson(json, &error));
        CHECK(campaign.empty());
        CHECK_FALSE(error.empty());
    }

    TEST_CASE("configured group speed validates the switch and positive value")
    {
        const std::string prefix = R"({"levels":[{"name":"test","clearCrystals":0,"waves":[{"name":"wave","groups":[{"type":"normal","count":2,)";
        const std::string suffix = R"(}]}]}]})";
        CampaignConfig campaign;
        std::string error;
        CHECK(campaign.loadFromJson(prefix + R"("useConfiguredSpeed":true,"configuredSpeed":72)" + suffix, &error));
        CHECK(campaign.levels()[0].waves[0].groups[0].useConfiguredSpeed);
        CHECK_EQ(campaign.levels()[0].waves[0].groups[0].configuredSpeed, doctest::Approx(72.0f));
        CHECK(campaign.loadFromJson(prefix + R"("useConfiguredSpeed":false,"configuredSpeed":72)" + suffix, &error));
        CHECK_FALSE(campaign.levels()[0].waves[0].groups[0].useConfiguredSpeed);
        CHECK_EQ(campaign.levels()[0].waves[0].groups[0].configuredSpeed, doctest::Approx(72.0f));
        for (const auto& fields : {R"("useConfiguredSpeed":true)",
                                   R"("useConfiguredSpeed":true,"configuredSpeed":0)",
                                   R"("useConfiguredSpeed":"yes","configuredSpeed":70)",
                                   R"("configuredSpeed":-1)"})
        {
            error.clear();
            CHECK_FALSE(campaign.loadFromJson(prefix + fields + suffix, &error));
            CHECK_FALSE(error.empty());
        }
    }

    TEST_CASE("mixed group rejects empty, unknown and ambiguous type lists")
    {
        const std::array<std::string, 5> groups = {
            R"({"types":[],"formation":"row"})",
            R"({"types":["normal","unknown"],"formation":"column"})",
            R"({"types":["normal",7],"formation":"row"})",
            R"({"type":"normal","count":2,"types":["fast","normal"],"formation":"row"})",
            R"({"types":["normal","fast"],"count":2,"formation":"column"})",
        };
        for (const auto& group : groups)
        {
            CampaignConfig campaign;
            std::string error;
            const std::string json = R"({"levels":[{"name":"broken","clearCrystals":1,"waves":[{"name":"wave","groups":[)" +
                                     group + R"(]}]}]})";
            CHECK_FALSE(campaign.loadFromJson(json, &error));
            CHECK(campaign.empty());
            CHECK_FALSE(error.empty());
        }
    }
}

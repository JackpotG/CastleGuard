#include "Campaign/CampaignConfig.h"
#include "Campaign/LevelModifiers.h"

#include "doctest/doctest.h"

#include <set>
#include <string>

namespace
{
// 最小的合法 v2 配表；片段替换后可单独验证精英和规则。
std::string campaignJson(const std::string& groups, const std::string& levelExtra = "")
{
    return R"({"version":2,"chapters":[{"id":"c1","name":"章"}],"levels":[{"id":"c1-01","chapter":"c1","name":"关",
        "clearCrystals":1)" + (levelExtra.empty() ? "" : "," + levelExtra) +
           R"(,"waves":[{"name":"波","groups":[)" + groups + R"(]}]}]})";
}

bool loads(const std::string& json, std::string* error = nullptr)
{
    CampaignConfig config;
    return config.loadFromJson(json, error);
}
}  // namespace

TEST_SUITE("LevelModifiers")
{
    TEST_CASE("every affix and rule has a unique id that round-trips and None has none")
    {
        std::set<std::string> seen;
        for (std::size_t i = 1; i < ELITE_AFFIX_COUNT; ++i)
        {
            const auto id = std::string(eliteAffixId(static_cast<EliteAffix>(i)));
            CHECK_FALSE(id.empty());
            CHECK(seen.insert(id).second);
            CHECK_EQ(eliteAffixFromString(id), static_cast<EliteAffix>(i));
        }
        for (std::size_t i = 1; i < BATTLE_RULE_COUNT; ++i)
        {
            const auto id = std::string(battleRuleId(static_cast<BattleRule>(i)));
            CHECK_FALSE(id.empty());
            CHECK(seen.insert(id).second);
            CHECK_EQ(battleRuleFromString(id), static_cast<BattleRule>(i));
        }
        CHECK(eliteAffixId(EliteAffix::None).empty());
        CHECK_FALSE(eliteAffixFromString("").has_value());
        CHECK_FALSE(eliteAffixFromString("Giant").has_value());
        CHECK_FALSE(battleRuleFromString("none").has_value());
    }

    TEST_CASE("elites are spread evenly through the group and never exceed the requested count")
    {
        const EliteSpec one{EliteAffix::Giant, 1};
        CHECK(one.covers(0, 1));
        CHECK(one.covers(2, 5));  // 一只精英落在五只的中间
        CHECK_FALSE(one.covers(1, 5));
        const EliteSpec two{EliteAffix::Swift, 2};
        CHECK(two.covers(2, 6));
        CHECK(two.covers(4, 6));
        for (int size = 1; size <= 12; ++size)
        {
            for (int wanted = 1; wanted <= size; ++wanted)
            {
                const EliteSpec spec{EliteAffix::Regen, wanted};
                int found = 0;
                for (int index = 0; index < size; ++index) found += spec.covers(index, size) ? 1 : 0;
                CHECK_MESSAGE(found == wanted, "size=", size, " wanted=", wanted, " found=", found);
            }
        }
        CHECK_FALSE(two.covers(-1, 6));
        CHECK_FALSE(two.covers(6, 6));
        CHECK_FALSE(EliteSpec{}.covers(0, 3));
        CHECK_FALSE((EliteSpec{EliteAffix::Giant, 0}).covers(0, 3));
    }

    TEST_CASE("groups parse elite affixes and levels parse rules")
    {
        CampaignConfig config;
        std::string error;
        const std::string groups = R"({"type":"normal","count":4,"elite":{"affix":"command","count":2}},
            {"types":["fast","normal","normal"],"elite":{"affix":"giant","count":1}})";
        REQUIRE_MESSAGE(config.loadFromJson(
            campaignJson(groups, R"("rule":"flank")"), &error), error);
        const auto& level = config.levels().front();
        const auto& first = level.waves.front().groups[0];
        CHECK_EQ(first.elite.affix, EliteAffix::Command);
        CHECK_EQ(first.elite.count, 2);
        CHECK_EQ(level.waves.front().groups[1].elite.affix, EliteAffix::Giant);
        CHECK_EQ(level.rule, BattleRule::Flank);

        // 没写这些字段的旧配表保持不变。
        REQUIRE(config.loadFromJson(campaignJson(R"({"type":"normal","count":3})")));
        const auto& plain = config.levels().front();
        CHECK_FALSE(plain.waves.front().groups[0].elite.active());
        CHECK_EQ(plain.rule, BattleRule::None);
    }

    TEST_CASE("elite configuration mistakes are rejected with a reason")
    {
        const auto rejects = [](const std::string& json) {
            std::string error;
            const bool ok = loads(json, &error);
            CHECK_FALSE(ok);
            CHECK_FALSE(error.empty());
        };
        const std::string normal = R"({"type":"normal","count":3)";
        rejects(campaignJson(normal + R"(,"elite":{"affix":"huge","count":1}})"));          // 未知词缀
        rejects(campaignJson(normal + R"(,"elite":{"affix":"giant","count":0}})"));         // 数量过小
        rejects(campaignJson(normal + R"(,"elite":{"affix":"giant","count":4}})"));         // 超过组大小
        rejects(campaignJson(normal + R"(,"elite":{"affix":"giant"}})"));                   // 缺数量
        rejects(campaignJson(normal + R"(,"elite":{"count":1}})"));                         // 缺词缀
        rejects(campaignJson(normal + R"(,"elite":{"affix":"giant","count":1,"extra":1}})")); // 多余字段
        rejects(campaignJson(normal + R"(,"elite":"giant"})"));                             // 类型错误
        rejects(campaignJson(R"({"type":"boss","count":1,"elite":{"affix":"giant","count":1}})")); // Boss 不套词缀
        rejects(campaignJson(R"({"types":["normal","boss"],"elite":{"affix":"giant","count":1}})"));
        rejects(campaignJson(normal + "}", R"("rule":"storm")"));                           // 未知规则
        rejects(campaignJson(normal + "}", R"("rule":3)"));
    }
}

TEST_CASE("Campaign presence is optional and only accepts explicit tutorial, story and boss markers")
{
    const auto normal=R"({"type":"normal","count":1})";
    CampaignConfig config;
    REQUIRE(config.loadFromJson(campaignJson(normal)));
    CHECK(config.levels()[0].presence==Attendance::Free);
    REQUIRE(config.loadFromJson(campaignJson(normal,R"("presence":"story")")));
    CHECK(config.levels()[0].presence==Attendance::Story);
    REQUIRE(config.loadFromJson(campaignJson(normal,R"("presence":"tutorial")")));
    CHECK(config.levels()[0].presence==Attendance::Tutorial);
    REQUIRE(config.loadFromJson(campaignJson(normal,R"("presence":"boss")")));
    CHECK(config.levels()[0].presence==Attendance::Boss);
    CHECK_FALSE(config.loadFromJson(campaignJson(normal,R"("presence":"auto")")));
    CHECK_FALSE(config.loadFromJson(campaignJson(normal,R"("presence":true)")));
}

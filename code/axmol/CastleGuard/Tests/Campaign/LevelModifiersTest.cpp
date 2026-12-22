#include "Campaign/CampaignConfig.h"
#include "Campaign/ChallengeTracker.h"
#include "Campaign/LevelModifiers.h"

#include "doctest/doctest.h"

#include <set>
#include <string>

namespace
{
// 最小的合法 v2 配表；片段替换后可单独验证精英、规则和挑战。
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
    TEST_CASE("every affix, rule and challenge has a unique id that round-trips and None has none")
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
        for (std::size_t i = 1; i < CHALLENGE_KIND_COUNT; ++i)
        {
            const auto id = std::string(challengeKindId(static_cast<ChallengeKind>(i)));
            CHECK_FALSE(id.empty());
            CHECK(seen.insert(id).second);
            CHECK_EQ(challengeKindFromString(id), static_cast<ChallengeKind>(i));
        }
        CHECK(eliteAffixId(EliteAffix::None).empty());
        CHECK_FALSE(eliteAffixFromString("").has_value());
        CHECK_FALSE(eliteAffixFromString("Giant").has_value());
        CHECK_FALSE(battleRuleFromString("none").has_value());
        CHECK_FALSE(challengeKindFromString("timelimit").has_value());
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

    TEST_CASE("groups parse elite affixes and levels parse rules and challenges")
    {
        CampaignConfig config;
        std::string error;
        const std::string groups = R"({"type":"normal","count":4,"elite":{"affix":"command","count":2}},
            {"types":["fast","normal","normal"],"elite":{"affix":"giant","count":1}})";
        REQUIRE_MESSAGE(config.loadFromJson(
            campaignJson(groups, R"("rule":"flank","challenge":{"kind":"timeLimit","target":120})"), &error), error);
        const auto& level = config.levels().front();
        const auto& first = level.waves.front().groups[0];
        CHECK_EQ(first.elite.affix, EliteAffix::Command);
        CHECK_EQ(first.elite.count, 2);
        CHECK_EQ(level.waves.front().groups[1].elite.affix, EliteAffix::Giant);
        CHECK_EQ(level.rule, BattleRule::Flank);
        CHECK_EQ(level.challenge.kind, ChallengeKind::TimeLimit);
        CHECK_EQ(level.challenge.target, 120);
        CHECK(level.hasEliteAffix(EliteAffix::Command));
        CHECK_FALSE(level.hasEliteAffix(EliteAffix::Regen));

        // 没写这些字段的旧配表保持不变。
        REQUIRE(config.loadFromJson(campaignJson(R"({"type":"normal","count":3})")));
        const auto& plain = config.levels().front();
        CHECK_FALSE(plain.waves.front().groups[0].elite.active());
        CHECK_EQ(plain.rule, BattleRule::None);
        CHECK_FALSE(plain.challenge.active());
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
        rejects(campaignJson(normal + "}", R"("challenge":{"kind":"speedrun","target":1})")); // 未知挑战
        rejects(campaignJson(normal + "}", R"("challenge":{"kind":"timeLimit"})"));          // 缺目标
        rejects(campaignJson(normal + "}", R"("challenge":{"kind":"timeLimit","target":29})"));
        rejects(campaignJson(normal + "}", R"("challenge":{"kind":"timeLimit","target":901})"));
        rejects(campaignJson(normal + "}", R"("challenge":{"kind":"spellLimit","target":21})"));
        rejects(campaignJson(normal + "}", R"("challenge":{"kind":"spellLimit","target":1.5})"));
        rejects(campaignJson(normal + "}", R"("challenge":{"kind":"spellLimit","target":-1})"));
        rejects(campaignJson(normal + "}", R"("challenge":{"kind":"spellLimit","target":1,"extra":1})"));
        rejects(campaignJson(normal + "}", R"("challenge":"timeLimit")"));
        // 没有号令精英就无法“斩首号令”。
        rejects(campaignJson(normal + "}", R"("challenge":{"kind":"commandFirst"})"));
        rejects(campaignJson(normal + R"(,"elite":{"affix":"giant","count":1}})", R"("challenge":{"kind":"commandFirst"})"));
    }

    TEST_CASE("challenge limits accept the boundaries and commandFirst needs no target")
    {
        const std::string normal = R"({"type":"normal","count":3)";
        CHECK(loads(campaignJson(normal + "}", R"("challenge":{"kind":"spellLimit","target":0})")));
        CHECK(loads(campaignJson(normal + "}", R"("challenge":{"kind":"spellLimit","target":20})")));
        CHECK(loads(campaignJson(normal + "}", R"("challenge":{"kind":"timeLimit","target":30})")));
        CHECK(loads(campaignJson(normal + "}", R"("challenge":{"kind":"timeLimit","target":900})")));
        CHECK(loads(campaignJson(normal + R"(,"elite":{"affix":"command","count":1}})",
                                 R"("challenge":{"kind":"commandFirst"})")));
        CHECK(loads(campaignJson(normal + R"(,"elite":{"affix":"command","count":1}})",
                                 R"("challenge":{"kind":"commandFirst","target":0})")));
        CHECK_FALSE(loads(campaignJson(normal + R"(,"elite":{"affix":"command","count":1}})",
                                       R"("challenge":{"kind":"commandFirst","target":1})")));
    }

    TEST_CASE("challenge tracker fails permanently on the first violation")
    {
        ChallengeTracker spells;
        spells.begin({ChallengeKind::SpellLimit, 2});
        spells.recordSpell();
        spells.recordSpell();
        CHECK_FALSE(spells.failed());
        CHECK(spells.met());
        spells.recordSpell();
        CHECK(spells.failed());
        CHECK_FALSE(spells.met());
        CHECK_EQ(spells.spellsCast(), 3);

        ChallengeTracker timed;
        timed.begin({ChallengeKind::TimeLimit, 60});
        timed.advance(59.9f);
        CHECK(timed.met());
        timed.advance(0.2f);
        CHECK(timed.failed());
        timed.advance(-5.0f);  // 负数不会倒退时间
        CHECK(timed.failed());

        ChallengeTracker command;
        command.begin({ChallengeKind::CommandFirst, 0});
        command.advance(1000.0f);
        command.recordSpell();
        CHECK(command.met());
        command.recordCommanderAtWall();
        CHECK_FALSE(command.met());

        ChallengeTracker idle;
        idle.begin({});
        CHECK_FALSE(idle.active());
        CHECK_FALSE(idle.failed());
        CHECK_FALSE(idle.met());  // 没有挑战就谈不上达成

        // begin 清掉上一局的记录。
        spells.begin({ChallengeKind::SpellLimit, 2});
        CHECK_EQ(spells.spellsCast(), 0);
        CHECK(spells.met());
    }
}

#include "Battle/BattleRules.h"
#include "Battle/EliteRules.h"
#include "Battle/ModifierBalance.h"

#include "doctest/doctest.h"
#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <set>
#include <vector>

namespace
{
std::string productionConfig()
{
    const auto path = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path() /
                      "Content/config/modifiers.json";
    std::ifstream input(path);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

std::string toJson(const rapidjson::Document& document)
{
    rapidjson::StringBuffer output;
    rapidjson::Writer<rapidjson::StringBuffer> writer(output);
    document.Accept(writer);
    return output.GetString();
}

rapidjson::Document parsed()
{
    rapidjson::Document document;
    document.Parse(productionConfig().c_str());
    REQUIRE_FALSE(document.HasParseError());
    return document;
}

// 按 "affixes.giant.hpScale" 这样的路径取到数值所在的对象和成员名。
rapidjson::Value* valueAt(rapidjson::Document& document, const std::string& path, std::string& member)
{
    rapidjson::Value* current = &document;
    std::size_t start = 0;
    while (true)
    {
        const auto dot = path.find('.', start);
        const std::string part = path.substr(start, dot == std::string::npos ? std::string::npos : dot - start);
        if (dot == std::string::npos)
        {
            member = part;
            return current;
        }
        current = &(*current)[part.c_str()];
        start = dot + 1;
    }
}
}  // namespace

TEST_SUITE("ModifierBalance")
{
    TEST_CASE("built-in defaults are exactly the production modifiers.json")
    {
        ModifierBalance defaults;
        ModifierBalance loaded;
        std::string error;
        REQUIRE_MESSAGE(loaded.loadFromJson(productionConfig(), &error), error);
        CHECK_EQ(loaded.giant().hpScale, defaults.giant().hpScale);
        CHECK_EQ(loaded.giant().bodyScale, defaults.giant().bodyScale);
        CHECK_EQ(loaded.giant().speedScale, defaults.giant().speedScale);
        CHECK_EQ(loaded.swift().speedScale, defaults.swift().speedScale);
        CHECK_EQ(loaded.swift().intervalScale, defaults.swift().intervalScale);
        CHECK_EQ(loaded.regen().idleSeconds, defaults.regen().idleSeconds);
        CHECK_EQ(loaded.regen().healPerSecond, defaults.regen().healPerSecond);
        CHECK_EQ(loaded.command().radius, defaults.command().radius);
        CHECK_EQ(loaded.command().speedScale, defaults.command().speedScale);
        CHECK_EQ(loaded.command().powerScale, defaults.command().powerScale);
        CHECK_EQ(loaded.eliteCoinBonus(), defaults.eliteCoinBonus());
        CHECK_EQ(loaded.flank().every, defaults.flank().every);
        CHECK_EQ(loaded.manaSurge().regenScale, defaults.manaSurge().regenScale);
        CHECK_EQ(loaded.headwind().arrowSpeedScale, defaults.headwind().arrowSpeedScale);
        CHECK_EQ(loaded.reinforce().perWave, defaults.reinforce().perWave);
        CHECK_EQ(loaded.reinforce().monster, defaults.reinforce().monster);
        for (std::size_t i = 1; i < ELITE_AFFIX_COUNT; ++i)
        {
            const auto id = static_cast<EliteAffix>(i);
            CHECK_EQ(loaded.text(id).name, defaults.text(id).name);
            CHECK_EQ(loaded.text(id).summary, defaults.text(id).summary);
            CHECK_FALSE(loaded.text(id).name.empty());
        }
        for (std::size_t i = 1; i < BATTLE_RULE_COUNT; ++i)
        {
            const auto id = static_cast<BattleRule>(i);
            CHECK_EQ(loaded.text(id).name, defaults.text(id).name);
            CHECK_EQ(loaded.text(id).summary, defaults.text(id).summary);
        }
        for (std::size_t i = 1; i < CHALLENGE_KIND_COUNT; ++i)
        {
            const auto id = static_cast<ChallengeKind>(i);
            CHECK_EQ(loaded.text(id).name, defaults.text(id).name);
            CHECK_EQ(loaded.text(id).summary, defaults.text(id).summary);
        }
    }

    TEST_CASE("every numeric field rejects values just outside its range and accepts the edges")
    {
        for (const auto& limit : ModifierBalance::limits())
        {
            for (const double value : {limit.minimum - 0.001, limit.maximum + 0.001})
            {
                auto document = parsed();
                std::string member;
                auto* owner = valueAt(document, limit.key, member);
                REQUIRE(owner->HasMember(member.c_str()));
                // 整数字段用整数越界，避免因类型不符而不是范围被拒。
                if ((*owner)[member.c_str()].IsInt())
                    (*owner)[member.c_str()].SetInt(static_cast<int>(std::lround(value < limit.minimum ? limit.minimum - 1 : limit.maximum + 1)));
                else
                    (*owner)[member.c_str()].SetDouble(value);
                ModifierBalance balance;
                std::string error;
                CHECK_MESSAGE(!balance.loadFromJson(toJson(document), &error), limit.key, " accepted ", value);
                CHECK_FALSE(error.empty());
            }
            for (const double value : {limit.minimum, limit.maximum})
            {
                auto document = parsed();
                std::string member;
                auto* owner = valueAt(document, limit.key, member);
                if ((*owner)[member.c_str()].IsInt())
                    (*owner)[member.c_str()].SetInt(static_cast<int>(value));
                else
                    (*owner)[member.c_str()].SetDouble(value);
                ModifierBalance balance;
                std::string error;
                CHECK_MESSAGE(balance.loadFromJson(toJson(document), &error), limit.key, " rejected edge ", value, ": ", error);
            }
        }
    }

    TEST_CASE("a damaged config is refused whole and leaves the previous values alone")
    {
        ModifierBalance balance;
        REQUIRE(balance.loadFromJson(productionConfig()));
        const auto before = balance.giant().hpScale;

        const auto expectRefused = [&](const std::function<void(rapidjson::Document&)>& damage) {
            auto document = parsed();
            document["affixes"]["giant"]["hpScale"].SetDouble(9.0);  // 一处合法改动不能被带入
            damage(document);
            std::string error;
            CHECK_FALSE(balance.loadFromJson(toJson(document), &error));
            CHECK_FALSE(error.empty());
            CHECK_EQ(balance.giant().hpScale, before);
        };
        expectRefused([](auto& d) { d["affixes"].RemoveMember("swift"); });
        expectRefused([](auto& d) { d["rules"].RemoveMember("flank"); });
        expectRefused([](auto& d) { d["challenges"].RemoveMember("timeLimit"); });
        expectRefused([](auto& d) { d.RemoveMember("eliteCoinBonus"); });
        expectRefused([](auto& d) { d["affixes"]["giant"].AddMember("typo", 1, d.GetAllocator()); });
        expectRefused([](auto& d) { d["affixes"]["giant"].RemoveMember("hpScale"); });
        expectRefused([](auto& d) { d["affixes"]["giant"]["name"].SetString("", d.GetAllocator()); });
        expectRefused([](auto& d) { d["affixes"]["giant"]["summary"].SetInt(1); });
        expectRefused([](auto& d) { d["rules"]["reinforce"]["monster"].SetString("boss", d.GetAllocator()); });
        expectRefused([](auto& d) { d["rules"]["reinforce"]["monster"].SetString("dragon", d.GetAllocator()); });
        expectRefused([](auto& d) { d["rules"]["flank"]["every"].SetDouble(2.5); });
        expectRefused([](auto& d) { d.AddMember("bonus", 1, d.GetAllocator()); });
        expectRefused([](auto& d) { d["challenges"]["spellLimit"].AddMember("max", 5, d.GetAllocator()); });
        CHECK_FALSE(balance.loadFromJson(""));
        CHECK_FALSE(balance.loadFromJson("[]"));
        CHECK_FALSE(balance.loadFromJson("{not json"));
        CHECK_EQ(balance.giant().hpScale, before);
    }

    TEST_CASE("loading replaces values and the challenge summary fills in its target")
    {
        auto document = parsed();
        document["affixes"]["giant"]["hpScale"].SetDouble(4.0);
        document["rules"]["reinforce"]["monster"].SetString("shield", document.GetAllocator());
        ModifierBalance balance;
        REQUIRE(balance.loadFromJson(toJson(document)));
        CHECK_EQ(balance.giant().hpScale, 4.0f);
        CHECK_EQ(balance.reinforce().monster, MonsterType::Shield);
        CHECK_EQ(balance.challengeSummary({ChallengeKind::SpellLimit, 3}), "法术施放不超过 3 次");
        CHECK_EQ(balance.challengeSummary({ChallengeKind::TimeLimit, 120}), "在 120 秒内通关");
        CHECK_EQ(balance.challengeSummary({ChallengeKind::CommandFirst, 0}), "不让任何号令精英抵达城墙");
    }
}

TEST_SUITE("EliteRules")
{
    TEST_CASE("each affix changes only what it promises and every elite pays more coins")
    {
        ModifierBalance balance;
        const auto none = eliteModifiers(EliteAffix::None, balance);
        CHECK_EQ(none.hpScale, 1.0f);
        CHECK_EQ(none.coinBonus, 0);

        const auto giant = eliteModifiers(EliteAffix::Giant, balance);
        CHECK_GT(giant.hpScale, 1.0f);
        CHECK_GT(giant.bodyScale, 1.0f);
        CHECK_LT(giant.speedScale, 1.0f);
        CHECK_EQ(giant.intervalScale, 1.0f);
        CHECK_EQ(giant.coinBonus, balance.eliteCoinBonus());

        const auto swift = eliteModifiers(EliteAffix::Swift, balance);
        CHECK_GT(swift.speedScale, 1.0f);
        CHECK_LT(swift.intervalScale, 1.0f);
        CHECK_EQ(swift.hpScale, 1.0f);
        CHECK_EQ(swift.bodyScale, 1.0f);

        for (const auto affix : {EliteAffix::Regen, EliteAffix::Command})
        {
            const auto plain = eliteModifiers(affix, balance);
            CHECK_EQ(plain.hpScale, 1.0f);
            CHECK_EQ(plain.bodyScale, 1.0f);
            CHECK_EQ(plain.speedScale, 1.0f);
            CHECK_EQ(plain.intervalScale, 1.0f);
            CHECK_EQ(plain.coinBonus, balance.eliteCoinBonus());
        }
    }

    TEST_CASE("regeneration waits for the idle time, heals by the missing amount and resets on damage")
    {
        RegenParameters parameters;
        parameters.idleSeconds = 2.0f;
        parameters.healPerSecond = 0.1f;
        float since = 0.0f;
        CHECK_EQ(regenHeal(since, 1.0f, 50.0f, 100.0f, parameters), 0.0f);  // 才 1 秒
        CHECK_EQ(regenHeal(since, 0.9f, 50.0f, 100.0f, parameters), 0.0f);  // 1.9 秒
        CHECK(regenHeal(since, 0.1f, 50.0f, 100.0f, parameters) == doctest::Approx(1.0f));  // 到 2 秒，本帧 0.1×10%×100
        CHECK(regenHeal(since, 1.0f, 50.0f, 100.0f, parameters) == doctest::Approx(10.0f));
        CHECK(regenHeal(since, 1.0f, 95.0f, 100.0f, parameters) == doctest::Approx(5.0f));  // 不超过缺失生命
        CHECK_EQ(regenHeal(since, 1.0f, 100.0f, 100.0f, parameters), 0.0f);                 // 满血不回
        since = 0.0f;  // 受伤后调用方清零
        CHECK_EQ(regenHeal(since, 1.0f, 50.0f, 100.0f, parameters), 0.0f);
        CHECK_EQ(regenHeal(since, -1.0f, 50.0f, 100.0f, parameters), 0.0f);  // 负的帧时间不倒扣也不回血
        CHECK_EQ(regenHeal(since, 5.0f, 0.0f, 0.0f, parameters), 0.0f);      // 无生命上限不除零
    }

    TEST_CASE("command range includes its edge and ignores the direction")
    {
        CommandParameters parameters;
        parameters.radius = 100.0f;
        CHECK(withinCommandRange(0, 0, parameters));
        CHECK(withinCommandRange(100, 0, parameters));
        CHECK(withinCommandRange(0, -100, parameters));
        CHECK(withinCommandRange(60, 80, parameters));
        CHECK_FALSE(withinCommandRange(61, 80, parameters));
        CHECK_FALSE(withinCommandRange(-100.5f, 0, parameters));
    }
}

TEST_SUITE("BattleRules")
{
    TEST_CASE("flanking sends every Nth spawn to alternating sides")
    {
        std::vector<FlankSide> sides;
        for (int i = 0; i < 12; ++i) sides.push_back(flankSide(i, 3));
        const std::vector<FlankSide> expected = {
            FlankSide::None, FlankSide::None, FlankSide::Left, FlankSide::None, FlankSide::None, FlankSide::Right,
            FlankSide::None, FlankSide::None, FlankSide::Left, FlankSide::None, FlankSide::None, FlankSide::Right};
        CHECK(sides == expected);
        CHECK_EQ(flankSide(0, 1), FlankSide::Left);
        CHECK_EQ(flankSide(1, 1), FlankSide::Right);
        CHECK_EQ(flankSide(2, 1), FlankSide::Left);
        CHECK_EQ(flankSide(5, 0), FlankSide::None);
        CHECK_EQ(flankSide(-1, 3), FlankSide::None);
    }

    TEST_CASE("reinforcements rotate through all four affixes and shift with the wave")
    {
        std::set<EliteAffix> seen;
        for (int slot = 0; slot < 4; ++slot) seen.insert(reinforcementAffix(0, slot));
        CHECK_EQ(seen.size(), 4u);
        CHECK_FALSE(seen.count(EliteAffix::None));
        CHECK_NE(reinforcementAffix(0, 0), reinforcementAffix(1, 0));
        CHECK_EQ(reinforcementAffix(0, 1), reinforcementAffix(1, 0));  // 后一波的起点接着上一波的第二个
        CHECK_EQ(reinforcementAffix(0, 0), reinforcementAffix(4, 0));
        CHECK_EQ(reinforcementAffix(2, -3), reinforcementAffix(2, 0));  // 非法槽位当作 0
    }
}

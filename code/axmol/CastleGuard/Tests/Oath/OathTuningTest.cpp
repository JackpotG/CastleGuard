#include "Oath/OathBattle.h"
#include "axmol.h"
#include "doctest/doctest.h"
#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

using namespace oath;

namespace
{
std::string fromPlanner(const char* tuning)
{
    rapidjson::Document doc;
    doc.Parse(ax::FileUtils::getInstance()->getStringFromFile("config/oath.json").c_str());
    doc.RemoveMember("tuning");
    rapidjson::Document values;
    if (tuning)
    {
        values.Parse(tuning);
        doc.AddMember("tuning", values.Move(), doc.GetAllocator());
    }
    rapidjson::StringBuffer buf;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buf);
    doc.Accept(writer);
    return buf.GetString();
}
}

TEST_CASE("Oath workbench packaged values reach the active machine, rules and orders")
{
    const auto text = ax::FileUtils::getInstance()->getStringFromFile("config/oath.json");
    Rollout rollout;
    REQUIRE(rollout.parse(text));
    const auto release = ax::FileUtils::getInstance()->getStringFromFile("config/release.json");
    REQUIRE(rollout.parseRelease(release));
    rapidjson::Document groups;
    groups.Parse(release.c_str());
    CHECK(rollout.autonomy == groups["oath"]["autonomyPercent"].GetInt());
    CHECK(rollout.casting == groups["oath"]["castingPercent"].GetInt());
    rapidjson::Document doc;
    doc.Parse(text.c_str());
    REQUIRE(doc.HasMember("tuning"));
    const auto& values = doc["tuning"];
    Progress p;
    p.restore("", rollout, 17);
    REQUIRE(p.machine.promote());
    CHECK(p.machine.floorLevel() == values["floorLevels"][0].GetInt());
    CHECK(p.machine.requiredTier(Tracker) == values["unlockTiers"][0].GetInt());
    CHECK(int(p.orders.priority) == values["initialPriority"].GetInt());
    CHECK(p.rules.tuning.crisisPercent == values["crisisPercent"].GetInt());
    CHECK(p.rules.tuning.energyCost == values["energyCost"].GetInt());
    CHECK(p.rules.tuning.bossFaith == values["bossFaith"].GetInt());
    CHECK(p.rules.tuning.markBonus == values["markBonus"].GetInt());
    CHECK(p.rules.advancePercent == doc["advancePercent"].GetInt());
    CHECK(p.rules.repeatPercent == doc["repeatPercent"].GetInt());
    CHECK(p.rules.tuning.raidChance == values["raidChance"].GetInt());
    CHECK(p.machine.tuning.reloadBase == doctest::Approx(values["reloadBase"].GetDouble()));
}

TEST_CASE("Oath workbench legacy settings and rejected updates leave the last valid configuration intact")
{
    Rollout rollout;
    REQUIRE(rollout.parse(fromPlanner(nullptr)));
    CHECK(rollout.machine.levelCaps[0] == 5);
    CHECK(rollout.economy.tuning.energyCap == 5);
    REQUIRE(rollout.parse(fromPlanner(R"({"reloadBase":1.75,"crisisPercent":42})")));
    for (const auto* bad : {"[]", R"({"levelCaps":[1]})", R"({"floorLevels":[1,3,9,15,14,30]})",
            R"({"levelCaps":[1,2,20,30,45,60]})", R"({"unlockTiers":[1,2,3,4,5,7]})",
            R"({"crisisPercent":false})", R"({"markBonus":1.5})", R"({"reloadBase":0})",
            R"({"energyCost":6})", R"({"lampDivisor":1})", R"({"turnBsae":2})"})
    {
        CHECK_FALSE(rollout.parse(fromPlanner(bad)));
        CHECK(rollout.machine.reloadBase == doctest::Approx(1.75));
        CHECK(rollout.economy.tuning.crisisPercent == 42);
    }
}

TEST_CASE("Oath changed progression applies before loading and preserves paid parts and existing orders")
{
    Progress original;
    original.player = 29;
    REQUIRE(original.machine.promote());
    REQUIRE(original.machine.promote());
    original.machine.levels[Ring] = 9;
    original.machine.levels[Tracker] = 8;
    original.machine.damage[Tracker] = 40;
    original.orders.priority = Policy::Healer;
    Rollout rollout;
    REQUIRE(rollout.parse(fromPlanner(R"({"levelCaps":[4,6,20,30,45,60],"unlockTiers":[3,3,3,2,4,5],
        "initialPriority":1,"initialReserve":2,"initialAuto":1,"initialCast":1})")));
    Progress p;
    p.restore("",rollout,99);
    CHECK(p.orders.autoBow);
    CHECK(p.orders.cast);
    CHECK(p.orders.reserve == 50);
    CHECK(p.orders.priority == Policy::Fast);
    p.restore(original.encode(),rollout,99);
    CHECK(p.player == 29);
    CHECK_FALSE(p.orders.autoBow);
    CHECK_FALSE(p.orders.cast);
    CHECK(p.orders.priority == Policy::Healer);
    CHECK(p.machine.levels[Ring] == 6);
    CHECK(p.machine.levels[Tracker] == 0);
    CHECK(p.machine.efficiency(Tracker) == 0);
    Progress previous;
    previous.restore(p.encode());
    CHECK(previous.machine.levels[Ring] == 9);
    CHECK(previous.machine.levels[Tracker] == 8);
    CHECK(previous.machine.damage[Tracker] == 40);
    REQUIRE(p.machine.promote());
    CHECK(p.machine.damage[Tracker] == 40);
    p.machine.damage[Tracker] = 0;
    REQUIRE(p.machine.promote());
    CHECK(p.machine.damage[Tracker] == 0);
}

TEST_CASE("Oath workbench changes real drive, sacrifice, miracles, faith and offline settlement")
{
    Rollout rollout;
    REQUIRE(rollout.parse(fromPlanner(R"({"reloadBase":1.75,"reloadGain":0,"energyCap":1,"energyCost":1,
        "sacrificeSeconds":1.5,"coreGain":0,"initialCast":1,"crisisPercent":42,"damageMin":2,"damageMax":2,
        "markBonus":75,"echoScale":0.17,"firstFaith":12,"raidChance":100,"raidPercent":10,"lossDivisor":1})")));
    Progress p;
    p.restore("",rollout,22);
    p.rules.casting = p.rules.autonomy = true;
    p.rules.ritual = Ritual::Sacrifice;
    p.rules.world = World::Independent;
    p.rules.raidCap = 80;
    p.rules.protectedCoins = 300;
    while (p.machine.tier < 5) REQUIRE(p.machine.promote());
    CHECK(Drive{}.interval(p.machine, 1) == doctest::Approx(1.75));
    const auto& t = p.rules.tuning;
    Rite cast;
    cast.onKill(t);
    CHECK(cast.advance(.1f,p,0,1) == -1);
    CHECK(cast.remaining() == doctest::Approx(1.5));
    CHECK(cast.advance(1.5f,p,0,1) == 1);
    CHECK(t.crisis(42,100));
    CHECK_FALSE(t.crisis(43,100));
    CHECK(t.markedDamage(20) == 35);
    CHECK(t.markedDamage(std::numeric_limits<int>::max()) == std::numeric_limits<int>::max());
    Miracles miracle;
    p.faith.tree[0] = 7;
    CHECK(miracle.invoke(p.faith,0,50,100,false,t) == Miracles::Effect::Slow);
    CHECK(miracle.timeScale() == doctest::Approx(.17));
    CHECK(p.faith.reward(p.rules.world,true,false,false,true,t) == 12);
    EconomyModel bank(400);
    std::vector<LevelConfig> levels(1);
    levels[0].id = "one";
    REQUIRE(p.start(Order::Advance,levels,1,{},100));
    p.beginReturn(1000);
    p.trip.transit = 60;
    SettlementSummary loss{true,false,false};
    Outcome battle;
    battle.gross = 100;
    p.settle(bank,loss,1,battle,levels,1,{});
    CHECK(p.report.lost == 60 + p.rules.repeatPercent);
    CHECK(p.report.raided == 10);
    CHECK(bank.totalCoins() == 390);
    CHECK(std::count(p.machine.damage.begin(),p.machine.damage.end(),20) == 1);
}


TEST_CASE("Oath release controls only grouping, and inline legacy groups remain readable")
{
    Rollout rollout;
    REQUIRE(rollout.parse(fromPlanner(R"({"firstFaith":37})")));
    CHECK(rollout.separateRelease);
    CHECK_FALSE(rollout.resolve(17).autonomy);
    CHECK_FALSE(rollout.parseRelease("{}"));
    CHECK(rollout.resolve(17).tuning.firstFaith == 37);
    REQUIRE(rollout.parseRelease(ax::FileUtils::getInstance()->getStringFromFile("config/release.json")));
    REQUIRE(rollout.parseRelease(R"({"version":1,"oath":{"worldWeights":[0,100,0],"ritualWeights":[0,0,100],"autonomyPercent":100,"castingPercent":0}})"));
    CHECK(rollout.resolve(17).world == World::Independent);
    CHECK(rollout.resolve(17).ritual == Ritual::Either);
    CHECK(rollout.resolve(17).autonomy);
    CHECK_FALSE(rollout.resolve(17).casting);
    CHECK(rollout.resolve(17).tuning.firstFaith == 37);
    CHECK_FALSE(rollout.parseRelease(R"({"version":1,"oath":{"worldWeights":[0,0,0],"ritualWeights":[0,0,100],"autonomyPercent":100,"castingPercent":0}})"));
    CHECK(rollout.resolve(17).world == World::Independent);

    rapidjson::Document legacy;
    legacy.Parse(fromPlanner(nullptr).c_str());
    legacy["version"] = 2;
    legacy.RemoveMember("tree");
    rapidjson::Document groups;
    groups.Parse(R"({"worldWeights":[100,0,0],"ritualWeights":[0,100,0],"autonomyPercent":0,"castingPercent":100})");
    for (auto& field : groups.GetObject()) legacy.AddMember(field.name, field.value, legacy.GetAllocator());
    rapidjson::StringBuffer buf;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buf);
    legacy.Accept(writer);
    REQUIRE(rollout.parse(buf.GetString()));
    CHECK_FALSE(rollout.separateRelease);
    CHECK(rollout.resolve(17).casting);
    CHECK_FALSE(rollout.resolve(17).autonomy);
}

#include "Campaign/CollectionModel.h"

#include "axmol.h"
#include "doctest/doctest.h"

#include <set>
#include <string>

namespace
{
using Types = std::set<MonsterType>;

// 给鬼魂和自爆怪配奖励，其余默认 0。
MonsterCodex rewardedCodex()
{
    MonsterCodex codex;
    const std::string json = R"({"monsters":{
      "ghost":{"codex":{"name":"幽灵怪","tactic":"等它现身再射。","note":"雾里一双眼。","reward":{"coins":3,"crystals":1}}},
      "bomber":{"codex":{"name":"自爆怪","tactic":"远远拦住它。","note":"半截引信。","reward":{"coins":2,"crystals":0}}}}})";
    std::string error;
    REQUIRE_MESSAGE(codex.loadFromJson(json, &error), error);
    return codex;
}

LevelConfig level(const std::string& id, std::initializer_list<MonsterType> types)
{
    LevelConfig config;
    config.id = id;
    WaveConfig wave;
    for (const auto type : types)
    {
        SpawnGroupConfig group;
        group.type = type;
        group.count = 1;
        wave.groups.push_back(group);
    }
    config.waves.push_back(wave);
    return config;
}
}  // namespace

TEST_SUITE("CollectionModel")
{
    TEST_CASE("a monster nobody has met is unseen, and a lost run only lets the player see it")
    {
        CodexProgress progress;
        const MonsterCodex codex;
        CHECK(progress.stateOf(MonsterType::Buckler) == CodexState::Unseen);

        const auto update = CollectionModel::settle(progress, false, {MonsterType::Normal, MonsterType::Buckler}, codex);
        CHECK(progress.stateOf(MonsterType::Buckler) == CodexState::Seen);
        CHECK(progress.stateOf(MonsterType::Normal) == CodexState::Seen);
        CHECK(progress.stateOf(MonsterType::Boss) == CodexState::Unseen);
        CHECK(progress.collected.empty());
        CHECK_EQ(update.newlySeen.size(), 2);
        CHECK(update.newlyCollected.empty());
        CHECK_FALSE(update.reward.any());
        CHECK(update.changed());
    }

    TEST_CASE("a cleared run collects every monster that took the field, including ones first met that run")
    {
        CodexProgress progress;
        const MonsterCodex codex;
        CollectionModel::settle(progress, false, {MonsterType::Ghost}, codex);

        const auto update = CollectionModel::settle(progress, true, {MonsterType::Ghost, MonsterType::Fast}, codex);
        CHECK(progress.stateOf(MonsterType::Ghost) == CodexState::Collected);
        CHECK(progress.stateOf(MonsterType::Fast) == CodexState::Collected);
        CHECK_EQ(update.newlyCollected.size(), 2);
        // 鬼魂早先遇见过，这局只新增了快速怪的“遇见”。
        REQUIRE_EQ(update.newlySeen.size(), 1);
        CHECK(update.newlySeen[0] == MonsterType::Fast);
        for (const auto type : progress.collected) CHECK(progress.seen.count(type));
    }

    TEST_CASE("the first collection pays once, later clears and losses do not pay again")
    {
        CodexProgress progress;
        const auto codex = rewardedCodex();

        auto lost = CollectionModel::settle(progress, false, {MonsterType::Ghost, MonsterType::Bomber}, codex);
        CHECK_FALSE(lost.reward.any());

        auto first = CollectionModel::settle(progress, true, {MonsterType::Ghost, MonsterType::Bomber, MonsterType::Normal}, codex);
        CHECK_EQ(first.reward.coins, 5);
        CHECK_EQ(first.reward.crystals, 1);
        CHECK_EQ(first.newlyCollected.size(), 3);

        auto again = CollectionModel::settle(progress, true, {MonsterType::Ghost, MonsterType::Bomber, MonsterType::Normal}, codex);
        CHECK_FALSE(again.reward.any());
        CHECK_FALSE(again.changed());
        auto losing = CollectionModel::settle(progress, false, {MonsterType::Ghost}, codex);
        CHECK_FALSE(losing.changed());
        CHECK_EQ(progress.collected.size(), 3);
    }

    TEST_CASE("an empty or invalid report changes nothing")
    {
        CodexProgress progress;
        const MonsterCodex codex;
        CHECK_FALSE(CollectionModel::settle(progress, true, {}, codex).changed());
        CHECK_FALSE(CollectionModel::settle(progress, true, {MonsterType::Count}, codex).changed());
        CHECK(progress == CodexProgress{});
    }

    TEST_CASE("backfill collects what cleared levels field, with the children they release, and nothing else")
    {
        const std::vector<LevelConfig> levels = {
            level("a", {MonsterType::Normal}),
            level("b", {MonsterType::Splitter, MonsterType::Ranged}),
            level("c", {MonsterType::Summoner}),
            level("d", {MonsterType::Boss}),
        };
        const auto none = CollectionModel::backfill({}, levels);
        CHECK(none == CodexProgress{});

        const auto some = CollectionModel::backfill({"a", "b"}, levels);
        CHECK(some.collected == Types{MonsterType::Normal, MonsterType::Splitter, MonsterType::Ranged, MonsterType::Fast});
        CHECK(some.seen == some.collected);
        CHECK(some.stateOf(MonsterType::Boss) == CodexState::Unseen);

        const auto summoner = CollectionModel::backfill({"c"}, levels);
        CHECK(summoner.collected == Types{MonsterType::Summoner, MonsterType::Normal});

        // 配表里没有的关卡 ID 被忽略。
        CHECK(CollectionModel::backfill({"unknown"}, levels) == CodexProgress{});
    }

    TEST_CASE("backfill handles mixed-type groups")
    {
        LevelConfig mixed;
        mixed.id = "mixed";
        WaveConfig wave;
        SpawnGroupConfig group;
        group.type = MonsterType::Normal;
        group.types = {MonsterType::Flyer, MonsterType::Healer};
        wave.groups.push_back(group);
        mixed.waves.push_back(wave);
        const auto progress = CollectionModel::backfill({"mixed"}, {mixed});
        // 混编组按 types 出怪，type 不出场。
        CHECK(progress.collected == Types{MonsterType::Flyer, MonsterType::Healer});
    }

    TEST_CASE("the production table backfills the first five levels to ordinary monsters only")
    {
        CampaignConfig campaign;
        std::string error;
        REQUIRE_MESSAGE(campaign.loadFromJson(ax::FileUtils::getInstance()->getStringFromFile("config/waves.json"), &error), error);
        const auto first = CollectionModel::backfill({"c1-01", "c1-02", "c1-03", "c1-04", "c1-05"}, campaign.levels());
        CHECK(first.collected == Types{MonsterType::Normal});

        std::set<std::string> everything;
        for (const auto& id : campaign.levelIds()) everything.insert(id);
        const auto all = CollectionModel::backfill(everything, campaign.levels());
        CHECK_EQ(all.collected.size(), static_cast<std::size_t>(MonsterType::Count));
    }

    TEST_CASE("the saved text roundtrips, tolerates damage, and never lists a collected monster as unseen")
    {
        CodexProgress progress;
        progress.seen = {MonsterType::Normal, MonsterType::Ghost, MonsterType::Boss};
        progress.collected = {MonsterType::Normal, MonsterType::Boss};
        CHECK(CollectionModel::decode(CollectionModel::encode(progress)) == progress);
        CHECK(CollectionModel::decode(CollectionModel::encode({})) == CodexProgress{});

        CHECK(CollectionModel::decode("") == CodexProgress{});
        CHECK(CollectionModel::decode("not json") == CodexProgress{});
        CHECK(CollectionModel::decode("[1,2]") == CodexProgress{});
        CHECK(CollectionModel::decode(R"({"seen":"normal"})") == CodexProgress{});

        // 未知名字、非字符串项被丢弃；只写了收录的怪物也算遇见过。
        const auto decoded = CollectionModel::decode(R"({"seen":["ghost",7,"dragon"],"collected":["fast","count",null]})");
        CHECK(decoded.collected == Types{MonsterType::Fast});
        CHECK(decoded.seen == Types{MonsterType::Ghost, MonsterType::Fast});
        CHECK(decoded.stateOf(MonsterType::Fast) == CodexState::Collected);
        CHECK(decoded.stateOf(MonsterType::Ghost) == CodexState::Seen);
    }
}

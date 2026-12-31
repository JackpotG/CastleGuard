#include "Progression/PlayerSaveStore.h"

#include "doctest/doctest.h"

#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

#include <map>

namespace
{
class MemoryStorage final : public PlayerSaveStorage
{
public:
    int read(const char* key, int fallback) const override
    {
        const auto it = values.find(key);
        return it == values.end() ? fallback : it->second;
    }

    void write(const char* key, int value) override { if (canWrite(key)) values[key] = value; }
    std::string readText(const char* key) const override { const auto it = texts.find(key); return it == texts.end() ? "" : it->second; }
    void writeText(const char* key, const std::string& value) override { if (canWrite(key)) texts[key] = value; }
    void flush() override { ++flushCount; }
    std::map<std::string, std::string> texts;

    std::map<std::string, int> values;
    int flushCount = 0;
    int writes = 0, interruptAfter = -1;
    std::string failedKey;

private:
    bool canWrite(const char* key)
    {
        if (failedKey == key || writes == interruptAfter) return false;
        ++writes;
        return true;
    }
};

// 与存档代码相同的校验和算法：用来造出上一版（v7）暂存的预写记录。
std::string checksum(const std::string& body)
{
    uint32_t hash = 2166136261u;
    for (const unsigned char byte : body) hash = (hash ^ byte) * 16777619u;
    return std::to_string(hash);
}

std::string asPreviousBuild(const std::string& record)
{
    const auto split = record.find('\n');
    rapidjson::Document doc;
    doc.Parse(record.substr(split + 1).c_str());
    REQUIRE(doc.IsObject());
    doc.RemoveMember("cg.save.codex");
    doc["cg.save.version"].SetInt(7);
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    doc.Accept(writer);
    const std::string body = buffer.GetString();
    return checksum(body) + '\n' + body;
}

std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)> skillDefinitions()
{
    std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)> skills;
    skills[0].id = SkillId::Fireball;
    skills[0].key = "fireball";
    skills[0].defaultUnlocked = true;
    skills[1].id = SkillId::Freeze;
    skills[1].key = "freeze";
    skills[2].id = SkillId::ArrowRain;
    skills[2].key = "arrow_rain";
    skills[3].id = SkillId::Lightning;
    skills[3].key = "lightning";
    return skills;
}
}  // namespace

TEST_SUITE("PlayerSaveStore")
{
    TEST_CASE("infinite levels roundtrip beyond the table and finite mode clamps the same save")
    {
        MemoryStorage storage;
        UpgradeDefinition upgrade;
        upgrade.key = "training";
        upgrade.costs = {5,10};
        upgrade.levelMode = UpgradeLevelMode::Infinite;
        PlayerSaveStore store(storage);
        PlayerSaveSnapshot saved;
        saved.upgradeLevels = {1250};
        store.save(saved, {upgrade}, skillDefinitions());
        CHECK_EQ(store.load({upgrade}, skillDefinitions()).upgradeLevels[0], 1250);
        upgrade.levelMode = UpgradeLevelMode::Finite;
        CHECK_EQ(store.load({upgrade}, skillDefinitions()).upgradeLevels[0], 2);
        storage.values["cg.save.upgrade.training"] = -3;
        upgrade.levelMode = UpgradeLevelMode::Infinite;
        CHECK_EQ(store.load({upgrade}, skillDefinitions()).upgradeLevels[0], 0);
    }
    TEST_CASE("older saves keep earned rewards and clamp upgrade levels")
    {
        MemoryStorage storage;
        storage.values = {{"cg.save.version", 3},
                          {"cg.save.coins", 25},
                          {"cg.save.crystals", 6},
                          {"cg.save.campaign.highestClearedStage", 4},
                          {"cg.save.upgrade.arrow_damage", 99},
                          {"cg.save.skill.freeze", 1}};
        UpgradeDefinition upgrade;
        upgrade.id = UpgradeId::ArrowDamage;
        upgrade.key = "arrow_damage";
        upgrade.costs = {8, 18};
        const auto snapshot = PlayerSaveStore(storage).load({upgrade}, skillDefinitions());

        CHECK_EQ(snapshot.version, 3);
        CHECK_EQ(snapshot.coins, 25);
        CHECK_EQ(snapshot.crystals, 6);
        CHECK_EQ(snapshot.highestClearedStage, 4);
        CHECK_EQ(snapshot.highestRewardedStage, 4);
        CHECK_EQ(snapshot.campaign.cleared.size(), 4);
        CHECK_EQ(snapshot.campaign.rewarded.size(), 4);
        CHECK_EQ(snapshot.campaign.currentLevelId, "c1-05");
        CHECK_EQ(snapshot.upgradeLevels[0], 2);
        CHECK(snapshot.skillUnlocked[0]);
        CHECK(snapshot.skillUnlocked[1]);
        CHECK_EQ(snapshot.wallKitStock, 0);
    }

    TEST_CASE("star records are optional in older saves and damaged entries are skipped")
    {
        MemoryStorage storage;
        UpgradeDefinition upgrade;
        upgrade.id = UpgradeId::ArrowDamage;
        upgrade.key = "arrow_damage";
        upgrade.costs = {8, 18};
        const auto skills = skillDefinitions();
        PlayerSaveSnapshot saved;
        saved.campaign = CampaignProgressionModel::migrateLegacy(3, 3, 50);
        PlayerSaveStore store(storage);
        store.save(saved, {upgrade}, skills);

        // 评级上线前的存档没有 stars 字段：进度照常读出，星为空，已通关关卡由模型补第一颗。
        storage.texts["cg.save.campaign.progress"] =
            R"({"cleared":["c1-01","c1-02"],"rewarded":["c1-01"],"personalBossWins":[],"currentLevelId":"c1-03"})";
        auto loaded = store.load({upgrade}, skills);
        CHECK_EQ(loaded.campaign.cleared.size(), 2);
        CHECK(loaded.campaign.stars.empty());

        // 坏条目逐个跳过：非法关卡 ID、缺字段、类型错、越界的位和百分比被收敛。
        storage.texts["cg.save.campaign.progress"] =
            R"({"cleared":["c1-01"],"rewarded":[],"personalBossWins":[],"currentLevelId":"c1-02","stars":{)"
            R"("c1-01":{"m":3,"w":55},"c1-02":{"m":15,"w":250},"c1-03":{"m":1},"c1-04":{"m":"x","w":1},)"
            R"("c1-05":7,"bad id!":{"m":1,"w":1},"c1-06":{"m":0,"w":0}}})";
        loaded = store.load({upgrade}, skills);
        CHECK_EQ(loaded.campaign.cleared.size(), 1);
        CHECK_EQ(loaded.campaign.stars.size(), 2);
        CHECK(loaded.campaign.stars.at("c1-01") == StarRecord{0b011, 55});
        CHECK(loaded.campaign.stars.at("c1-02") == StarRecord{0b111, 100});
    }

    TEST_CASE("current save preserves keys and values across round trip")
    {
        MemoryStorage storage;
        UpgradeDefinition upgrade;
        upgrade.id = UpgradeId::ArrowDamage;
        upgrade.key = "arrow_damage";
        upgrade.costs = {8, 18};
        const auto skills = skillDefinitions();
        PlayerSaveSnapshot saved;
        saved.oath = R"({"v":1,"player":42,"tier":1})";
        saved.coins = 39;
        saved.crystals = 7;
        saved.highestClearedStage = 5;
        saved.highestRewardedStage = 4;
        saved.campaign = CampaignProgressionModel::migrateLegacy(5, 4, 50);
        saved.campaign.personalBossWins.insert("boss");
        saved.campaign.stars["c1-02"] = {0b011, 80};
        saved.campaign.stars["c1-04"] = {0b111, 100};
        saved.wallKitStock = 2;
        saved.manaCharmStock = 1;
        saved.upgradeLevels = {1};
        saved.skillUnlocked[static_cast<size_t>(SkillId::Lightning)] = true;
        saved.codex.seen = {MonsterType::Normal, MonsterType::Buckler};
        saved.codex.collected = {MonsterType::Normal};

        PlayerSaveStore store(storage);
        store.save(saved, {upgrade}, skills);
        const auto loaded = store.load({upgrade}, skills);

        CHECK_EQ(storage.values.at("cg.save.version"), 8);
        CHECK_EQ(loaded.version, 8);
        CHECK(loaded.codex == saved.codex);
        CHECK(storage.texts.at("cg.save.codex").find("buckler") != std::string::npos);
        CHECK_EQ(loaded.oath, saved.oath);
        storage.texts.erase("cg.save.oath");
        CHECK(store.load({upgrade},skills).oath.empty());
        CHECK(loaded.campaign.personalBossWins == saved.campaign.personalBossWins);
        CHECK(loaded.campaign.cleared == saved.campaign.cleared);
        CHECK(loaded.campaign.rewarded == saved.campaign.rewarded);
        CHECK(loaded.campaign.stars == saved.campaign.stars);
        CHECK_EQ(loaded.campaign.currentLevelId, "c1-06");
        CHECK_EQ(storage.values.at("cg.save.upgrade.arrow_damage"), 1);
        CHECK_EQ(storage.values.at("cg.save.skill.lightning"), 1);
        CHECK_EQ(storage.flushCount, 3); // 预写、发布分键、清除预写记录。
        CHECK_EQ(loaded.coins, saved.coins);
        CHECK_EQ(loaded.highestRewardedStage, saved.highestRewardedStage);
        CHECK_EQ(loaded.wallKitStock, saved.wallKitStock);
        CHECK_EQ(loaded.manaCharmStock, saved.manaCharmStock);
        CHECK(loaded.skillUnlocked[static_cast<size_t>(SkillId::Lightning)]);
    }

    TEST_CASE("every interrupted write restores a single delivery with the matching campaign and wallet")
    {
        const auto skills = skillDefinitions();
        UpgradeDefinition upgrade;
        upgrade.key = "training";
        upgrade.costs = {5, 10};
        PlayerSaveSnapshot before;
        before.coins = 500;
        before.oath = R"({"v":1,"player":42,"transit":20,"order":1,"level":"c1-24","start":100})";
        before.campaign = CampaignProgressionModel::migrateLegacy(23, 23, 50);
        before.highestClearedStage = before.highestRewardedStage = 23;
        PlayerSaveSnapshot after = before;
        after.oath = R"({"v":1,"player":42,"transit":0,"order":0,"delivered":37,"unread":1})";
        after.coins = 537;
        after.crystals = 4;
        after.experience = 60;
        after.highestClearedStage = after.highestRewardedStage = 24;
        after.campaign = CampaignProgressionModel::migrateLegacy(24, 24, 50);
        after.upgradeLevels = {2};
        after.codex.seen = {MonsterType::Normal, MonsterType::Fast};
        after.codex.collected = {MonsterType::Normal};
        after.researchLoadout[0] = ResearchSpellId::Fireball;
        after.skillUnlocked[0] = true;

        MemoryStorage original;
        original.values["cg.save.upgrade.removed"] = 9;
        original.texts["other"] = "untouched";
        PlayerSaveStore(original).save(before, {upgrade}, skills);
        const int writeCount = original.writes;
        REQUIRE_GT(writeCount, 1);
        for (int cut = 0; cut < writeCount; ++cut)
        {
            CAPTURE(cut);
            MemoryStorage storage = original;
            storage.interruptAfter = storage.writes + cut;
            PlayerSaveStore store(storage);
            CHECK_EQ(store.save(after, {upgrade}, skills), cut > 0);
            // 第一笔预写都没有落盘时，保留完整的上一档。其后恢复最新整笔。
            const auto& expected = cut == 0 ? before : after;
            const auto pending = storage.readText("cg.save.pending");
            CHECK_EQ(!pending.empty(), cut > 0);
            const auto interrupted = store.load({upgrade}, skills);
            CHECK_EQ(interrupted.coins, expected.coins);
            CHECK_EQ(interrupted.oath, expected.oath);
            CHECK_EQ(interrupted.campaign.cleared, expected.campaign.cleared);
            CHECK(interrupted.codex == expected.codex);
            CHECK_EQ(storage.readText("cg.save.pending"), pending);

            storage.interruptAfter = -1;
            for (int boot = 0; boot < 2; ++boot)
            {
                const auto saved = store.load({upgrade}, skills);
                CHECK_EQ(saved.coins, expected.coins);
                CHECK_EQ(saved.crystals, expected.crystals);
                CHECK_EQ(saved.experience, expected.experience);
                CHECK_EQ(saved.oath, expected.oath);
                CHECK_EQ(saved.campaign.rewarded, expected.campaign.rewarded);
                CHECK_EQ(saved.campaign.currentLevelId, expected.campaign.currentLevelId);
                CHECK(saved.codex == expected.codex);
                CHECK_EQ(saved.upgradeLevels.at(0), cut == 0 ? 0 : 2);
                CHECK_EQ(saved.skillUnlocked[0], expected.skillUnlocked[0]);
                CHECK(saved.researchLoadout == expected.researchLoadout);
                CHECK(storage.readText("cg.save.pending").empty());
                CHECK_EQ(storage.values.at("cg.save.upgrade.removed"), 9);
                CHECK_EQ(storage.texts.at("other"), "untouched");
            }
        }
    }

    TEST_CASE("a single missing key keeps the pending save until every absolute value is durable")
    {
        const auto skills = skillDefinitions();
        for (const auto* key : {"cg.save.oath", "cg.save.coins"})
        {
            CAPTURE(key);
            MemoryStorage storage;
            PlayerSaveStore store(storage);
            PlayerSaveSnapshot saved;
            saved.oath = R"({"v":1,"player":5,"transit":20})";
            saved.coins = 500;
            store.save(saved, {}, skills);
            storage.failedKey = key;
            saved.oath = R"({"v":1,"player":5,"transit":0})";
            saved.coins = 520;
            store.save(saved, {}, skills);
            const auto pending = storage.readText("cg.save.pending");
            REQUIRE_FALSE(pending.empty());
            const auto loaded = store.load({}, skills);
            CHECK_EQ(loaded.coins, 520);
            CHECK_EQ(loaded.oath, saved.oath);
            CHECK_EQ(storage.readText("cg.save.pending"), pending);
            storage.failedKey.clear();
            CHECK_EQ(store.load({}, skills).coins, 520);
            CHECK_EQ(storage.values.at("cg.save.coins"), 520);
            CHECK_EQ(storage.texts.at("cg.save.oath"), saved.oath);
            CHECK(storage.readText("cg.save.pending").empty());
            storage.values["cg.save.coins"] = 100;
            CHECK_EQ(store.load({}, skills).coins, 100);
        }
    }

    TEST_CASE("damaged pending records cannot replace valid v7 keys")
    {
        MemoryStorage storage;
        const auto skills = skillDefinitions();
        PlayerSaveStore store(storage);
        PlayerSaveSnapshot saved;
        saved.coins = 500;
        store.save(saved, {}, skills);
        storage.interruptAfter = storage.writes + 1;
        saved.coins = 520;
        store.save(saved, {}, skills);
        auto& record = storage.texts.at("cg.save.pending");
        const auto amount = record.find("520", record.find("cg.save.coins"));
        REQUIRE_NE(amount, std::string::npos);
        record[amount] = '9';
        storage.interruptAfter = -1;
        CHECK_EQ(store.load({}, skills).coins, 500);
        record.resize(record.size() / 2);
        CHECK_EQ(store.load({}, skills).coins, 500);
        CHECK_EQ(storage.values.at("cg.save.coins"), 500);
    }

    TEST_CASE("a v7 save has no codex, loads as v7 so the game can backfill, and the next save is v8")
    {
        MemoryStorage storage;
        const auto skills = skillDefinitions();
        PlayerSaveStore store(storage);
        PlayerSaveSnapshot saved;
        saved.coins = 77;
        saved.campaign = CampaignProgressionModel::migrateLegacy(3, 3, 50);
        store.save(saved, {}, skills);
        // 还原成升级前的存档：版本 7，没有图鉴键。
        storage.values["cg.save.version"] = 7;
        storage.texts.erase("cg.save.codex");

        const auto old = store.load({}, skills);
        CHECK_EQ(old.version, 7);
        CHECK_EQ(old.coins, 77);
        CHECK_EQ(old.campaign.cleared.size(), 3);
        CHECK(old.codex == CodexProgress{});

        PlayerSaveSnapshot upgraded = old;
        upgraded.codex.seen = upgraded.codex.collected = {MonsterType::Normal};
        REQUIRE(store.save(upgraded, {}, skills));
        const auto reloaded = store.load({}, skills);
        CHECK_EQ(reloaded.version, 8);
        CHECK(reloaded.codex == upgraded.codex);
        CHECK_EQ(reloaded.coins, 77);
    }

    TEST_CASE("a pending record staged by the v7 build is still recovered, and mixing versions is refused")
    {
        const auto skills = skillDefinitions();
        MemoryStorage storage;
        PlayerSaveStore store(storage);
        PlayerSaveSnapshot saved;
        saved.coins = 500;
        store.save(saved, {}, skills);
        storage.interruptAfter = storage.writes + 1;
        saved.coins = 520;
        saved.campaign = CampaignProgressionModel::migrateLegacy(2, 2, 50);
        store.save(saved, {}, skills);
        const auto staged = storage.texts.at("cg.save.pending");
        storage.interruptAfter = -1;

        storage.texts["cg.save.pending"] = asPreviousBuild(staged);
        const auto recovered = store.load({}, skills);
        CHECK_EQ(recovered.version, 7);
        CHECK_EQ(recovered.coins, 520);
        CHECK_EQ(recovered.campaign.cleared.size(), 2);
        CHECK(recovered.codex == CodexProgress{});
        CHECK(storage.readText("cg.save.pending").empty());

        // v8 记录缺图鉴、或 v7 记录带图鉴，都是被改坏的记录，不能覆盖有效存档。
        MemoryStorage damaged;
        PlayerSaveStore damagedStore(damaged);
        saved.coins = 500;
        damagedStore.save(saved, {}, skills);
        damaged.interruptAfter = damaged.writes + 1;
        saved.coins = 520;
        damagedStore.save(saved, {}, skills);
        damaged.interruptAfter = -1;
        auto record = damaged.texts.at("cg.save.pending");
        const auto split = record.find('\n');
        rapidjson::Document doc;
        doc.Parse(record.substr(split + 1).c_str());
        REQUIRE(doc.IsObject());
        doc.RemoveMember("cg.save.codex");
        rapidjson::StringBuffer buffer;
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        doc.Accept(writer);
        damaged.texts["cg.save.pending"] = checksum(buffer.GetString()) + '\n' + buffer.GetString();
        CHECK_EQ(damagedStore.load({}, skills).coins, 500);
        CHECK_EQ(damaged.values.at("cg.save.coins"), 500);
    }

    TEST_CASE("a damaged codex text loads as empty without disturbing the rest of the save")
    {
        const auto skills = skillDefinitions();
        MemoryStorage storage;
        PlayerSaveStore store(storage);
        PlayerSaveSnapshot saved;
        saved.coins = 41;
        saved.codex.seen = saved.codex.collected = {MonsterType::Fast};
        store.save(saved, {}, skills);
        storage.texts["cg.save.codex"] = "{broken";
        const auto loaded = store.load({}, skills);
        CHECK_EQ(loaded.version, 8);
        CHECK_EQ(loaded.coins, 41);
        CHECK(loaded.codex == CodexProgress{});
    }
}

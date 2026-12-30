#include "Progression/PlayerSaveStore.h"

#include "doctest/doctest.h"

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
        saved.wallKitStock = 2;
        saved.manaCharmStock = 1;
        saved.upgradeLevels = {1};
        saved.skillUnlocked[static_cast<size_t>(SkillId::Lightning)] = true;

        PlayerSaveStore store(storage);
        store.save(saved, {upgrade}, skills);
        const auto loaded = store.load({upgrade}, skills);

        CHECK_EQ(storage.values.at("cg.save.version"), 7);
        CHECK_EQ(loaded.oath, saved.oath);
        storage.texts.erase("cg.save.oath");
        CHECK(store.load({upgrade},skills).oath.empty());
        CHECK(loaded.campaign.personalBossWins == saved.campaign.personalBossWins);
        CHECK(loaded.campaign.cleared == saved.campaign.cleared);
        CHECK(loaded.campaign.rewarded == saved.campaign.rewarded);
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
}

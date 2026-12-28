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

    void write(const char* key, int value) override { values[key] = value; }
    std::string readText(const char* key) const override { const auto it = texts.find(key); return it == texts.end() ? "" : it->second; }
    void writeText(const char* key, const std::string& value) override { texts[key] = value; }
    void flush() override { ++flushCount; }
    std::map<std::string, std::string> texts;

    std::map<std::string, int> values;
    int flushCount = 0;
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
        CHECK_EQ(storage.flushCount, 1);
        CHECK_EQ(loaded.coins, saved.coins);
        CHECK_EQ(loaded.highestRewardedStage, saved.highestRewardedStage);
        CHECK_EQ(loaded.wallKitStock, saved.wallKitStock);
        CHECK_EQ(loaded.manaCharmStock, saved.manaCharmStock);
        CHECK(loaded.skillUnlocked[static_cast<size_t>(SkillId::Lightning)]);
    }
}

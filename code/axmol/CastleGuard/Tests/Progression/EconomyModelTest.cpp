#include "Campaign/CampaignConfig.h"
#include "Progression/GameData.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <array>
#include <limits>

TEST_SUITE("EconomyModel")
{
    TEST_CASE("victory banks kill coins and clear crystals")
    {
        EconomyModel economy(10, 2);
        economy.startRun();
        CHECK(economy.recordKill());
        CHECK(economy.recordKill());
        CHECK_EQ(economy.runKills(), 2);
        CHECK_EQ(economy.runCoins(), 2 * EconomyModel::COINS_PER_KILL);

        const auto result = economy.settle(true);
        CHECK(result.committed);
        CHECK(result.victory);
        CHECK_EQ(result.kills, 2);
        CHECK_EQ(result.coinsEarned, 2);
        CHECK_EQ(result.crystalsEarned, EconomyModel::CLEAR_CRYSTAL_REWARD);
        CHECK_EQ(result.totalCoins, 12);
        CHECK_EQ(result.totalCrystals, 7);
    }

    TEST_CASE("defeat keeps kill coins but grants no crystals")
    {
        EconomyModel economy;
        economy.startRun();
        CHECK(economy.recordKill());

        const auto result = economy.settle(false);
        CHECK(result.committed);
        CHECK_FALSE(result.victory);
        CHECK_EQ(result.coinsEarned, EconomyModel::COINS_PER_KILL);
        CHECK_EQ(result.crystalsEarned, 0);
        CHECK_EQ(result.totalCoins, EconomyModel::COINS_PER_KILL);
        CHECK_EQ(result.totalCrystals, 0);
    }

    TEST_CASE("kill rewards use each monster's coin tier and keep it after retreat")
    {
        EconomyModel economy(5, 0);
        economy.startRun();
        CHECK(economy.recordKill(1));
        CHECK(economy.recordKill(4));
        CHECK(economy.recordKill(15));
        CHECK_EQ(economy.runKills(), 3);
        CHECK_EQ(economy.runCoins(), 20);

        const auto result = economy.settle(false);
        CHECK_EQ(result.coinsEarned, 20);
        CHECK_EQ(result.totalCoins, 25);
    }

    TEST_CASE("each level can provide its configured crystal reward")
    {
        EconomyModel economy;
        economy.startRun();

        const auto result = economy.settle(true, 2);

        CHECK(result.committed);
        CHECK_EQ(result.crystalsEarned, 2);
        CHECK_EQ(result.totalCrystals, 2);
    }

    TEST_CASE("settlement reports the actual wallet change near the coin and crystal limits")
    {
        constexpr int limit = std::numeric_limits<int>::max();
        EconomyModel economy(limit - 3, limit - 1);
        economy.startRun();
        REQUIRE(economy.recordKill(10));
        const auto first = economy.settle(true, 5);
        REQUIRE(first.committed);
        CHECK_EQ(first.coinsEarned, 3);
        CHECK_EQ(first.crystalsEarned, 1);
        CHECK_EQ(first.totalCoins, limit);
        CHECK_EQ(first.totalCrystals, limit);
        CHECK_EQ(economy.runCoins(), 10);

        economy.startRun();
        REQUIRE(economy.recordKill(10));
        const auto full = economy.settle(true, 5);
        REQUIRE(full.committed);
        CHECK_EQ(full.kills, 1);
        CHECK_EQ(full.coinsEarned, 0);
        CHECK_EQ(full.crystalsEarned, 0);
        CHECK_EQ(economy.totalCoins(), limit);
        CHECK_EQ(economy.totalCrystals(), limit);
    }

    TEST_CASE("settlement is idempotent and kills outside a run are ignored")
    {
        EconomyModel economy(3, 4);
        CHECK_FALSE(economy.recordKill());

        economy.startRun();
        CHECK(economy.recordKill());
        const auto first = economy.settle(true);
        const auto second = economy.settle(true);

        CHECK(first.committed);
        CHECK_FALSE(second.committed);
        CHECK_EQ(economy.totalCoins(), 4);
        CHECK_EQ(economy.totalCrystals(), 9);
        CHECK_FALSE(economy.recordKill());
    }

    TEST_CASE("starting another run clears only temporary rewards")
    {
        EconomyModel economy(8, 6);
        economy.startRun();
        CHECK(economy.recordKill());
        economy.startRun();

        CHECK_EQ(economy.runKills(), 0);
        CHECK_EQ(economy.runCoins(), 0);
        CHECK_EQ(economy.totalCoins(), 8);
        CHECK_EQ(economy.totalCrystals(), 6);
    }

    TEST_CASE("practice settlement reports kills without banking temporary rewards")
    {
        EconomyModel economy(8, 6);
        economy.startRun();
        CHECK(economy.recordKill());
        CHECK(economy.recordKill());

        const auto result = economy.discardRun(true);

        CHECK(result.committed);
        CHECK(result.victory);
        CHECK_EQ(result.kills, 2);
        CHECK_EQ(result.coinsEarned, 0);
        CHECK_EQ(result.crystalsEarned, 0);
        CHECK_EQ(result.totalCoins, 8);
        CHECK_EQ(result.totalCrystals, 6);
        CHECK_FALSE(economy.runActive());
        CHECK_FALSE(economy.recordKill());
    }

    TEST_CASE("permanent grants are clamped to non-negative amounts")
    {
        EconomyModel economy(3, 2);
        CHECK_EQ(economy.grantCoins(7), 7);
        CHECK_EQ(economy.grantCrystals(4), 4);
        CHECK_EQ(economy.grantCoins(-100), 0);
        CHECK_EQ(economy.grantCrystals(-100), 0);

        CHECK_EQ(economy.totalCoins(), 10);
        CHECK_EQ(economy.totalCrystals(), 6);
    }

    TEST_CASE("replaying the current wave rewinds only unbanked wave rewards")
    {
        EconomyModel economy(5, 1);
        economy.startRun();
        CHECK(economy.recordKill());
        economy.checkpointRun();
        CHECK(economy.recordKill());
        CHECK(economy.recordKill());

        economy.rewindToCheckpoint();

        CHECK_EQ(economy.runKills(), 1);
        CHECK_EQ(economy.runCoins(), EconomyModel::COINS_PER_KILL);
        CHECK_EQ(economy.totalCoins(), 5);
        CHECK_EQ(economy.totalCrystals(), 1);
    }
}

TEST_SUITE("ProgressionModel")
{
    const UpgradeDefinition damageUpgrade{UpgradeId::ArrowDamage, "arrow_damage", "Damage", "More damage",
                                             Currency::Coins, {8, 18}, {1, 2, 3}};
    const SkillDefinition lightning{SkillId::Lightning, "lightning", "Lightning", "Stun enemies", 5, false};

    TEST_CASE("upgrade purchase spends the configured currency and raises one level")
    {
        EconomyModel economy(20, 0);
        ProgressionModel progression;

        const auto result = progression.purchaseUpgrade(economy, damageUpgrade);

        CHECK(result.purchased());
        CHECK_EQ(result.cost, 8);
        CHECK_EQ(progression.upgradeLevel(UpgradeId::ArrowDamage), 1);
        CHECK_EQ(economy.totalCoins(), 12);
    }

    TEST_CASE("failed purchase never changes wallet or progression")
    {
        EconomyModel economy(7, 4);
        ProgressionModel progression;

        const auto upgradeResult = progression.purchaseUpgrade(economy, damageUpgrade);
        const auto skillResult   = progression.unlockSkill(economy, lightning);

        CHECK_EQ(upgradeResult.status, PurchaseStatus::InsufficientFunds);
        CHECK_EQ(skillResult.status, PurchaseStatus::InsufficientFunds);
        CHECK_EQ(progression.upgradeLevel(UpgradeId::ArrowDamage), 0);
        CHECK_FALSE(progression.isSkillUnlocked(SkillId::Lightning));
        CHECK_EQ(economy.totalCoins(), 7);
        CHECK_EQ(economy.totalCrystals(), 4);
    }

    TEST_CASE("max level and repeated skill unlock are idempotent")
    {
        EconomyModel economy(100, 20);
        ProgressionModel progression;
        progression.setUpgradeLevel(UpgradeId::ArrowDamage, damageUpgrade.maxLevel());

        const auto maxResult    = progression.purchaseUpgrade(economy, damageUpgrade);
        const auto firstUnlock  = progression.unlockSkill(economy, lightning);
        const auto secondUnlock = progression.unlockSkill(economy, lightning);

        CHECK_EQ(maxResult.status, PurchaseStatus::MaxLevel);
        CHECK(firstUnlock.purchased());
        CHECK_EQ(secondUnlock.status, PurchaseStatus::AlreadyUnlocked);
        CHECK_EQ(economy.totalCoins(), 100);
        CHECK_EQ(economy.totalCrystals(), 15);
    }

    TEST_CASE("free progression reward raises a level without spending currency")
    {
        EconomyModel economy(5, 2);
        ProgressionModel progression;

        CHECK(progression.grantUpgradeLevel(damageUpgrade));
        CHECK_EQ(progression.upgradeLevel(UpgradeId::ArrowDamage), 1);
        CHECK_EQ(economy.totalCoins(), 5);
        progression.setUpgradeLevel(UpgradeId::ArrowDamage, damageUpgrade.maxLevel());
        CHECK_FALSE(progression.grantUpgradeLevel(damageUpgrade));
    }

    TEST_CASE("the first milestone skill unlocks at stage three")
    {
        ProgressionModel progression;
        const std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)> skills = {
            SkillDefinition{SkillId::Fireball, "fireball", "Fireball", "AOE", 0, false, 3},
            SkillDefinition{SkillId::Freeze, "freeze", "Freeze", "Control", 0, false, 4},
            SkillDefinition{SkillId::ArrowRain, "arrow_rain", "Rain", "AOE", 0, false, 5},
            SkillDefinition{SkillId::Lightning, "lightning", "Lightning", "Stun", 5, false, 0},
        };

        CHECK(progression.unlockSkillsForStage(2, skills).empty());
        CHECK_FALSE(progression.isSkillUnlocked(SkillId::Fireball));

        const auto stageThree = progression.unlockSkillsForStage(3, skills);
        REQUIRE_EQ(stageThree.size(), 1);
        CHECK_EQ(stageThree.front(), SkillId::Fireball);
        CHECK(progression.isSkillUnlocked(SkillId::Fireball));
        CHECK_FALSE(progression.isSkillUnlocked(SkillId::Freeze));
        CHECK(progression.unlockSkillsForStage(3, skills).empty());

        const auto stageFive = progression.unlockSkillsForStage(5, skills);
        CHECK_EQ(stageFive.size(), 2);
        CHECK(progression.isSkillUnlocked(SkillId::Freeze));
        CHECK(progression.isSkillUnlocked(SkillId::ArrowRain));
        CHECK_FALSE(progression.isSkillUnlocked(SkillId::Lightning));
    }
}

TEST_SUITE("CampaignProgressionModel")
{
    TEST_CASE("progress advances sequentially and final stage remains replayable")
    {
        CampaignProgressionModel campaign({"c1-01", "c1-02", "c1-03", "c1-04", "c1-05"});

        CHECK_EQ(campaign.nextStage(), 1);
        CHECK_FALSE(campaign.completeStage(3));
        CHECK_EQ(campaign.highestClearedStage(), 0);

        CHECK(campaign.completeStage(1));
        CHECK_EQ(campaign.nextStage(), 2);
        CHECK_FALSE(campaign.completeStage(1));
        CHECK(campaign.completeStage(2));
        CHECK(campaign.completeStage(3));
        CHECK(campaign.completeStage(4));
        CHECK(campaign.completeStage(5));
        CHECK_EQ(campaign.nextStage(), 5);
        CHECK_FALSE(campaign.completeStage(5));
    }

    TEST_CASE("first-clear rewards remain pending and can only be claimed in order")
    {
        CampaignProgressionModel campaign({"c1-01", "c1-02", "c1-03"}, CampaignProgressionModel::migrateLegacy(3, 1, 3));
        CHECK_EQ(campaign.pendingRewardStage(), 2);
        CHECK_FALSE(campaign.claimRewardStage(3));
        CHECK(campaign.claimRewardStage(2));
        CHECK_EQ(campaign.pendingRewardStage(), 3);
        CHECK(campaign.claimRewardStage(3));
        CHECK_EQ(campaign.pendingRewardStage(), 0);
        CHECK_FALSE(campaign.claimRewardStage(3));
    }

    TEST_CASE("clears without loot stay resolved when loot is enabled again")
    {
        CampaignProgressionModel campaign({"c1-01", "c1-02", "c1-03", "c1-04", "c1-05"});
        CHECK_FALSE(campaign.completeStage(2, false));
        REQUIRE(campaign.completeStage(1, false));
        CHECK_EQ(campaign.pendingRewardStage(), 0);
        CHECK_EQ(campaign.nextStage(), 2);

        CampaignProgressionModel reopened({"c1-01", "c1-02", "c1-03", "c1-04", "c1-05"}, campaign.state());
        CHECK_FALSE(reopened.completeStage(1));
        CHECK_FALSE(reopened.claimRewardStage(1));
        REQUIRE(reopened.completeStage(2));
        CHECK_EQ(reopened.pendingRewardStage(), 2);
        CHECK(reopened.claimRewardStage(2));
    }

    TEST_CASE("insert, reorder and restore use stable identities and retain claimed rewards")
    {
        CampaignProgressionModel model({"c1-02", "new-level", "c1-01", "c1-03"},
            CampaignProgressionModel::migrateLegacy(2, 1, 50));
        CHECK_EQ(model.nextStage(), 2);
        CHECK_EQ(model.state().currentLevelId, "new-level");
        CHECK_EQ(model.pendingRewardStage(), 1);
        REQUIRE(model.claimRewardStage(1));
        REQUIRE(model.completeStage(2, false));
        CHECK_EQ(model.nextStage(), 4);
        CHECK_EQ(model.pendingRewardStage(), 0);
        CampaignProgressionModel removed({"c1-03"}, model.state());
        CampaignProgressionModel restored({"c1-01", "c1-02", "new-level", "c1-03"}, removed.state());
        CHECK_EQ(restored.nextStage(), 4);
        CHECK_EQ(restored.pendingRewardStage(), 0);
        CHECK_FALSE(restored.completeStage(1));
    }

    TEST_CASE("fiftieth stage remains replayable after a sequential clear")
    {
        std::vector<std::string> ids;
        for (int stage = 1; stage <= 50; ++stage) ids.push_back(legacyLevelId(stage));
        CampaignProgressionModel campaign(ids, CampaignProgressionModel::migrateLegacy(48, 48, 50));
        CHECK_EQ(campaign.nextStage(), 49);
        CHECK(campaign.completeStage(49));
        CHECK_EQ(campaign.nextStage(), 50);
        CHECK(campaign.completeStage(50));
        CHECK_EQ(campaign.nextStage(), 50);
        CHECK_FALSE(campaign.completeStage(50));
    }
}

TEST_SUITE("ProductionProgressionCatalog")
{
    TEST_CASE("original reconstruction has three tracks and nine independently levelled spells")
    {
        const auto& data = GameData::getInstance();
        REQUIRE(data.usesResearchTree());
        const auto& nodes = data.upgradeDefinitions();
        REQUIRE_EQ(nodes.size(), 24);
        CHECK_EQ(std::count_if(nodes.begin(), nodes.end(), [](const auto& node) { return node.track == UpgradeTrack::Bow; }), 7);
        CHECK_EQ(std::count_if(nodes.begin(), nodes.end(), [](const auto& node) { return node.track == UpgradeTrack::Magic; }), 10);
        CHECK_EQ(std::count_if(nodes.begin(), nodes.end(), [](const auto& node) { return node.track == UpgradeTrack::Defense; }), 7);
        CHECK(validUpgradeTree(nodes));
        for (int i = 0; i < static_cast<int>(ResearchSpellId::Count); ++i)
        {
            const auto* node = data.researchSpell(static_cast<ResearchSpellId>(i));
            REQUIRE(node);
            CHECK_EQ(node->spell.levels.size(), node->costs.size() + 1);
        }
        CHECK_EQ(data.arrowDamage(), 20);
        CHECK_EQ(data.attributeValue("mana_capacity"), 100);
        CHECK_EQ(data.attributeValue("wall_armor"), 0);
        CHECK_EQ(wallDamageAfterArmor(5, 2), 3);
        CHECK_EQ(wallDamageAfterArmor(1, 3), 1);
    }

    TEST_CASE("knockback is unavailable until strong shot is purchased")
    {
        const auto& data = GameData::getInstance();
        const auto& strike = data.upgradeDefinition(UpgradeId::HeavyStrike);
        const auto& attributes = data.upgradeAttributes();
        const auto attribute = std::find_if(attributes.begin(), attributes.end(), [](const auto& item) {
            return item.key == "heavy_strike";
        });
        REQUIRE(attribute != attributes.end());
        CHECK_EQ(attribute->baseValue, 0);
        ProgressionModel progression;
        const auto distance = [&] {
            return evaluateUpgradeAttribute(*attribute, data.upgradeDefinitions(), progression);
        };
        CHECK_EQ(distance(), 0);
        EconomyModel wallet(100, 0);
        CHECK_EQ(progression.purchaseUpgrade(wallet, strike).status, PurchaseStatus::PrerequisiteLocked);
        progression.setUpgradeLevel(UpgradeId::ArrowDamage, 3);
        REQUIRE(progression.purchaseUpgrade(wallet, strike).purchased());
        CHECK_GT(distance(), 0);
    }

    TEST_CASE("research tree rejects invalid levels, overlapping nodes and cross-track edges")
    {
        const auto& data = GameData::getInstance();
        const auto original = data.upgradeDefinitions();
        auto nodes = original;
        const auto* spell = data.researchSpell(ResearchSpellId::Meteor);
        REQUIRE(spell);
        const auto index = static_cast<size_t>(spell->id);
        nodes[index].prerequisites[0].level = 100;
        CHECK_FALSE(validUpgradeTree(nodes));
        nodes = original;
        nodes[index].spell.levels.pop_back();
        CHECK_FALSE(validUpgradeTree(nodes));
        nodes = original;
        nodes[index].track = UpgradeTrack::Bow;
        CHECK_FALSE(validUpgradeTree(nodes));
    }

    TEST_CASE("production catalog places its first automatic skill at stage three")
    {
        const auto& data = GameData::getInstance();
        int firstUnlockStage = 999;
        for (int i = 0; i < static_cast<int>(SkillId::Count); ++i)
        {
            const auto& definition = data.skillDefinition(static_cast<SkillId>(i));
            if (definition.unlockStage > 0)
            {
                firstUnlockStage = std::min(firstUnlockStage, definition.unlockStage);
            }
        }

        CHECK_EQ(firstUnlockStage, 3);
        CHECK_EQ(data.skillDefinition(SkillId::Fireball).unlockStage, 3);
        CHECK_FALSE(data.skillDefinition(SkillId::Fireball).defaultUnlocked);
        const auto& freeze = data.skillDefinition(SkillId::Freeze);
        const auto& arrowRain = data.skillDefinition(SkillId::ArrowRain);
        const auto& lightning = data.skillDefinition(SkillId::Lightning);
        REQUIRE_EQ(freeze.prerequisites.size(), 1);
        REQUIRE_EQ(arrowRain.prerequisites.size(), 1);
        REQUIRE_EQ(lightning.prerequisites.size(), 1);
        CHECK_EQ(freeze.prerequisites[0], SkillId::Fireball);
        CHECK_EQ(arrowRain.prerequisites[0], SkillId::Freeze);
        CHECK_EQ(lightning.prerequisites[0], SkillId::Fireball);
        CHECK_EQ(data.skillDefinition(SkillId::Lightning).treeRow, 1);
        CHECK_EQ(data.skillDefinition(SkillId::Lightning).treeX, doctest::Approx(0.73f));
    }

    TEST_CASE("research tree rejects cycles, overlapping nodes and unreachable milestones")
    {
        const auto& data = GameData::getInstance();
        std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)> skills;
        for (size_t i = 0; i < skills.size(); ++i)
            skills[i] = data.skillDefinition(static_cast<SkillId>(i));
        REQUIRE(validResearchTree(skills));

        skills[1].treeX = skills[3].treeX;
        CHECK_FALSE(validResearchTree(skills));
        skills[1] = data.skillDefinition(SkillId::Freeze);

        skills[0].prerequisite = SkillId::Freeze;
        CHECK_FALSE(validResearchTree(skills));
        skills[0] = data.skillDefinition(SkillId::Fireball);

        skills[1].unlockStage = 2;
        CHECK_FALSE(validResearchTree(skills));
        skills[1] = data.skillDefinition(SkillId::Freeze);

        skills[3].unlockCost = 0;
        CHECK_FALSE(validResearchTree(skills));
    }

    TEST_CASE("multiple spell prerequisites gate both purchases and milestone unlocks")
    {
        const auto& data = GameData::getInstance();
        auto lightning = data.skillDefinition(SkillId::Lightning);
        lightning.prerequisites = {SkillId::Fireball, SkillId::Freeze};
        ProgressionModel progress;
        EconomyModel wallet(0, 20);
        progress.setSkillUnlocked(SkillId::Fireball, true);
        CHECK_EQ(progress.unlockSkill(wallet, lightning).status, PurchaseStatus::PrerequisiteLocked);
        CHECK_EQ(wallet.totalCrystals(), 20);
        progress.setSkillUnlocked(SkillId::Fireball, false);
        progress.setSkillUnlocked(SkillId::Freeze, true);
        CHECK_FALSE(progress.meetsSkillPrerequisites(lightning));
        progress.setSkillUnlocked(SkillId::Fireball, true);
        REQUIRE(progress.unlockSkill(wallet, lightning).purchased());
        CHECK_EQ(wallet.totalCrystals(), 15);

        std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)> skills;
        for (size_t i = 0; i < skills.size(); ++i) skills[i] = data.skillDefinition(static_cast<SkillId>(i));
        skills[2].prerequisites = {SkillId::Fireball, SkillId::Freeze};
        CHECK(validResearchTree(skills));
        progress.setSkillUnlocked(SkillId::Fireball, false);
        progress.setSkillUnlocked(SkillId::Freeze, false);
        CHECK(progress.unlockSkillsForStage(2, skills).empty());
        CHECK_FALSE(progress.isSkillUnlocked(SkillId::ArrowRain));
        const auto unlocked = progress.unlockSkillsForStage(5, skills);
        CHECK_EQ(unlocked.size(), 3);
        CHECK(progress.isSkillUnlocked(SkillId::ArrowRain));
        skills[2].prerequisites.push_back(SkillId::Freeze);
        CHECK_FALSE(validResearchTree(skills));
    }

    TEST_CASE("research prerequisites block purchases without spending crystals")
    {
        EconomyModel economy(0, 8);
        ProgressionModel progression;
        const auto& lightning = GameData::getInstance().skillDefinition(SkillId::Lightning);

        const auto blocked = progression.unlockSkill(economy, lightning);
        CHECK_EQ(blocked.status, PurchaseStatus::PrerequisiteLocked);
        CHECK_EQ(economy.totalCrystals(), 8);
        progression.setSkillUnlocked(SkillId::Fireball, true);
        const auto purchased = progression.unlockSkill(economy, lightning);
        CHECK(purchased.purchased());
        CHECK_EQ(economy.totalCrystals(), 3);
    }
}

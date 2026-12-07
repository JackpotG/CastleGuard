#include "Progression/GameData.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <array>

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
        economy.grantCoins(7);
        economy.grantCrystals(4);
        economy.grantCoins(-100);
        economy.grantCrystals(-100);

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
        CampaignProgressionModel campaign;

        CHECK_EQ(campaign.nextStage(5), 1);
        CHECK_FALSE(campaign.completeStage(3, 5));
        CHECK_EQ(campaign.highestClearedStage(), 0);

        CHECK(campaign.completeStage(1, 5));
        CHECK_EQ(campaign.nextStage(5), 2);
        CHECK_FALSE(campaign.completeStage(1, 5));
        CHECK(campaign.completeStage(2, 5));
        CHECK(campaign.completeStage(3, 5));
        CHECK(campaign.completeStage(4, 5));
        CHECK(campaign.completeStage(5, 5));
        CHECK_EQ(campaign.nextStage(5), 5);
        CHECK_FALSE(campaign.completeStage(5, 5));
    }

    TEST_CASE("first-clear rewards remain pending and can only be claimed in order")
    {
        CampaignProgressionModel campaign(3, 1);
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
        CampaignProgressionModel campaign;
        CHECK_FALSE(campaign.completeStage(2, 5, false));
        REQUIRE(campaign.completeStage(1, 5, false));
        CHECK_EQ(campaign.pendingRewardStage(), 0);
        CHECK_EQ(campaign.nextStage(5), 2);

        CampaignProgressionModel reopened(campaign.highestClearedStage(), campaign.highestRewardedStage());
        CHECK_FALSE(reopened.completeStage(1, 5));
        CHECK_FALSE(reopened.claimRewardStage(1));
        REQUIRE(reopened.completeStage(2, 5));
        CHECK_EQ(reopened.pendingRewardStage(), 2);
        CHECK(reopened.claimRewardStage(2));
    }

    TEST_CASE("fiftieth stage remains replayable after a sequential clear")
    {
        CampaignProgressionModel campaign(48, 48);
        CHECK_EQ(campaign.nextStage(50), 49);
        CHECK(campaign.completeStage(49, 50));
        CHECK_EQ(campaign.nextStage(50), 50);
        CHECK(campaign.completeStage(50, 50));
        CHECK_EQ(campaign.nextStage(50), 50);
        CHECK_FALSE(campaign.completeStage(50, 50));
    }
}

TEST_SUITE("ProductionProgressionCatalog")
{
    TEST_CASE("bow mastery and magic study have separate upgrade tracks")
    {
        const auto& data = GameData::getInstance();
        const auto& strike = data.upgradeDefinition(UpgradeId::HeavyStrike);
        const auto& precision = data.upgradeDefinition(UpgradeId::Precision);
        const auto& mana = data.upgradeDefinition(UpgradeId::ManaFlow);
        const auto& multiShot = data.upgradeDefinition(UpgradeId::MultiShot);
        const auto& efficiency = data.upgradeDefinition(UpgradeId::SpellEfficiency);
        CHECK_EQ(data.upgradeDefinition(UpgradeId::ArrowDamage).name, "力量");
        CHECK_EQ(data.upgradeDefinition(UpgradeId::FireRate).name, "敏捷");
        CHECK_EQ(data.upgradeDefinition(UpgradeId::ArrowDamage).track, UpgradeTrack::Bow);
        CHECK_EQ(data.upgradeDefinition(UpgradeId::FireRate).track, UpgradeTrack::Bow);
        CHECK_EQ(strike.track, UpgradeTrack::Bow);
        CHECK_EQ(precision.track, UpgradeTrack::Bow);
        REQUIRE_EQ(strike.prerequisites.size(), 2);
        CHECK_EQ(strike.prerequisites[0].id, UpgradeId::ArrowDamage);
        CHECK_EQ(strike.prerequisites[0].level, 5);
        CHECK_EQ(strike.prerequisites[1].id, UpgradeId::FireRate);
        CHECK_EQ(strike.prerequisites[1].level, 1);
        CHECK_EQ(strike.treeRow, 1);
        CHECK_EQ(strike.treeX, doctest::Approx(0.5f));
        CHECK_EQ(strike.values[1], doctest::Approx(72.0f));
        REQUIRE_EQ(precision.prerequisites.size(), 1);
        CHECK_EQ(precision.prerequisites[0].id, UpgradeId::ArrowDamage);
        CHECK_EQ(precision.prerequisites[0].level, 3);
        CHECK_EQ(precision.values[1], doctest::Approx(0.12f));
        REQUIRE_EQ(multiShot.prerequisites.size(), 1);
        CHECK_EQ(multiShot.prerequisites[0].id, UpgradeId::FireRate);
        CHECK_EQ(multiShot.prerequisites[0].level, 2);
        CHECK_EQ(multiShot.track, UpgradeTrack::Bow);
        CHECK_EQ(mana.prerequisite, UpgradeId::None);
        CHECK_EQ(mana.track, UpgradeTrack::Magic);
        CHECK_EQ(mana.values[1], doctest::Approx(1.5f));
        CHECK_EQ(efficiency.track, UpgradeTrack::Magic);
        CHECK_EQ(efficiency.values[0], doctest::Approx(1.0f));
        CHECK_EQ(efficiency.values[3], doctest::Approx(0.7f));
        CHECK_EQ(data.spellManaCostMultiplier(), doctest::Approx(1.0f));

        EconomyModel economy(0, 10);
        ProgressionModel progression;
        const auto& knockback = data.upgradeAttributes().at(static_cast<size_t>(UpgradeId::HeavyStrike));
        const auto knockbackDistance = [&] {
            return evaluateUpgradeAttribute(knockback, data.upgradeDefinitions(), progression);
        };
        CHECK_EQ(knockback.baseValue, 0.0f);
        CHECK_EQ(knockbackDistance(), 0.0f);
        CHECK_EQ(progression.purchaseUpgrade(economy, strike).status, PurchaseStatus::PrerequisiteLocked);
        CHECK_EQ(economy.totalCrystals(), 10);
        progression.setUpgradeLevel(UpgradeId::ArrowDamage, 5);
        CHECK_EQ(progression.purchaseUpgrade(economy, strike).status, PurchaseStatus::PrerequisiteLocked);
        progression.setUpgradeLevel(UpgradeId::FireRate, 1);
        CHECK_EQ(knockbackDistance(), 0.0f);
        CHECK(progression.purchaseUpgrade(economy, strike).purchased());
        CHECK_EQ(knockbackDistance(), doctest::Approx(72.0f));
        CHECK_EQ(economy.totalCrystals(), 6);

        EconomyModel bowEconomy(200, 0);
        ProgressionModel bowProgression;
        CHECK_EQ(bowProgression.purchaseUpgrade(bowEconomy, multiShot).status,
                 PurchaseStatus::PrerequisiteLocked);
        bowProgression.setUpgradeLevel(UpgradeId::FireRate, 2);
        CHECK(bowProgression.purchaseUpgrade(bowEconomy, multiShot).purchased());

        ProgressionModel oldSave;
        oldSave.setUpgradeLevel(UpgradeId::MultiShot, 1);
        CHECK(oldSave.purchaseUpgrade(bowEconomy, multiShot).purchased());
        CHECK_EQ(oldSave.upgradeLevel(UpgradeId::MultiShot), 2);

        EconomyModel magicEconomy(100, 10);
        ProgressionModel magicProgression;
        CHECK(magicProgression.purchaseUpgrade(magicEconomy, mana).purchased());
        CHECK(magicProgression.purchaseUpgrade(magicEconomy, efficiency).purchased());
        CHECK_EQ(magicProgression.upgradeLevel(UpgradeId::SpellEfficiency), 1);
        CHECK_EQ(progression.purchaseUpgrade(economy, strike).status, PurchaseStatus::MaxLevel);
        CHECK_EQ(economy.totalCrystals(), 6);
    }

    TEST_CASE("research upgrade tree rejects cycles and unreachable requirements")
    {
        const auto& data = GameData::getInstance();
        std::array<UpgradeDefinition, static_cast<size_t>(UpgradeId::Count)> upgrades;
        for (size_t i = 0; i < upgrades.size(); ++i)
            upgrades[i] = data.upgradeDefinition(static_cast<UpgradeId>(i));
        REQUIRE(validUpgradeTree(upgrades));

        upgrades[static_cast<size_t>(UpgradeId::HeavyStrike)].prerequisites[0].level = 6;
        CHECK_FALSE(validUpgradeTree(upgrades));
        upgrades[static_cast<size_t>(UpgradeId::HeavyStrike)] = data.upgradeDefinition(UpgradeId::HeavyStrike);

        upgrades[static_cast<size_t>(UpgradeId::HeavyStrike)].treeX =
            data.upgradeDefinition(UpgradeId::Precision).treeX;
        CHECK_FALSE(validUpgradeTree(upgrades));
        upgrades[static_cast<size_t>(UpgradeId::HeavyStrike)] = data.upgradeDefinition(UpgradeId::HeavyStrike);

        upgrades[static_cast<size_t>(UpgradeId::ArrowDamage)].treeRow = 1;
        CHECK_FALSE(validUpgradeTree(upgrades));
        upgrades[static_cast<size_t>(UpgradeId::ArrowDamage)] = data.upgradeDefinition(UpgradeId::ArrowDamage);

        upgrades[static_cast<size_t>(UpgradeId::ArrowDamage)].prerequisite = UpgradeId::HeavyStrike;
        upgrades[static_cast<size_t>(UpgradeId::ArrowDamage)].requiredLevel = 1;
        CHECK_FALSE(validUpgradeTree(upgrades));
        upgrades[static_cast<size_t>(UpgradeId::ArrowDamage)] = data.upgradeDefinition(UpgradeId::ArrowDamage);

        upgrades[static_cast<size_t>(UpgradeId::HeavyStrike)].track = UpgradeTrack::Magic;
        CHECK_FALSE(validUpgradeTree(upgrades));
    }

    TEST_CASE("wall armor reduces each hit but cannot make attacks harmless")
    {
        const auto& armor = GameData::getInstance().upgradeDefinition(UpgradeId::WallArmor);
        CHECK_EQ(armor.values.size(), 4);
        CHECK_EQ(armor.values[0], doctest::Approx(0.0f));
        CHECK_EQ(armor.values[3], doctest::Approx(3.0f));
        CHECK_EQ(wallDamageAfterArmor(5, 0), 5);
        CHECK_EQ(wallDamageAfterArmor(5, 2), 3);
        CHECK_EQ(wallDamageAfterArmor(1, 3), 1);
        CHECK_EQ(wallDamageAfterArmor(0, 3), 0);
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

#include "Progression/GameData.h"
#include "doctest/doctest.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace
{
std::string infiniteFixture()
{
    std::ifstream input(std::filesystem::path(__FILE__).parent_path().parent_path() / "fixtures/infinite-upgrades.json");
    std::ostringstream text;
    text << input.rdbuf();
    return text.str();
}
}

TEST_SUITE("UpgradeLevelCurve")
{
    TEST_CASE("infinite purchase crosses the table boundary and feeds combat attributes")
    {
        std::vector<UpgradeDefinition> nodes;
        REQUIRE(parseUpgradeCatalog(infiniteFixture(), nodes));
        REQUIRE_EQ(nodes.size(), 2);
        const auto& node = nodes[0];
        CHECK(node.isInfinite());
        CHECK_EQ(node.configuredLevels(), 2);
        ProgressionModel progression;
        EconomyModel economy(100, 0);
        for (const int expectedCost : {5, 10, 15, 20})
        {
            const auto result = progression.purchaseUpgrade(economy, node);
            REQUIRE(result.purchased());
            CHECK_EQ(result.cost, expectedCost);
        }
        CHECK_EQ(progression.upgradeLevel(node.id), 4);
        CHECK_EQ(economy.totalCoins(), 50);
        CHECK_EQ(node.costAtLevel(4), 25);
        const auto attributes = defaultUpgradeAttributes();
        CHECK_EQ(evaluateUpgradeAttribute(attributes[0], nodes, progression), doctest::Approx(9));
        CHECK_EQ(evaluateUpgradeAttribute(attributes[1], nodes, progression), doctest::Approx(.648));
        CHECK(progression.grantUpgradeLevel(node));
        CHECK_EQ(progression.upgradeLevel(node.id), 5);
        CHECK_EQ(economy.totalCoins(), 50);
        economy = EconomyModel(0, 0);
        CHECK_EQ(progression.purchaseUpgrade(economy, node).status, PurchaseStatus::InsufficientFunds);
        CHECK_EQ(progression.upgradeLevel(node.id), 5);
    }

    TEST_CASE("infinite parents support prerequisites beyond the table and finite children still stop")
    {
        std::vector<UpgradeDefinition> nodes;
        REQUIRE(parseUpgradeCatalog(infiniteFixture(), nodes));
        ProgressionModel progression;
        EconomyModel economy(0, 6);
        CHECK_EQ(progression.purchaseUpgrade(economy, nodes[1]).status, PurchaseStatus::PrerequisiteLocked);
        CHECK_EQ(economy.totalCrystals(), 6);
        progression.setUpgradeLevel(nodes[0].id, 100);
        CHECK(progression.purchaseUpgrade(economy, nodes[1]).purchased());
        CHECK_EQ(progression.purchaseUpgrade(economy, nodes[1]).status, PurchaseStatus::MaxLevel);
        CHECK_EQ(economy.totalCrystals(), 3);
    }

    TEST_CASE("large levels saturate prices safely and keep effect numbers finite")
    {
        std::vector<UpgradeDefinition> nodes;
        REQUIRE(parseUpgradeCatalog(infiniteFixture(), nodes));
        auto& node = nodes[0];
        const int boundary = std::numeric_limits<int>::max();
        CHECK_EQ(node.costAtLevel(boundary - 1), boundary);
        CHECK_EQ(node.costAtLevel(-1), 0);
        CHECK_FALSE(node.canUpgrade(boundary));
        CHECK_EQ(node.costAtLevel(boundary), 0);
        CHECK(std::isfinite(node.effectValueAtLevel(node.effects[0], boundary)));
        CHECK_GT(node.effectValueAtLevel(node.effects[1], boundary), 0);
        node.effects[1].growth.value = 2;
        CHECK(std::isfinite(node.effectValueAtLevel(node.effects[1], boundary)));
        ProgressionModel progression;
        progression.setUpgradeLevel(node.id, boundary - 1);
        EconomyModel economy(boundary, 0);
        CHECK(progression.purchaseUpgrade(economy, node).purchased());
        CHECK_EQ(progression.upgradeLevel(node.id), boundary);
        CHECK_EQ(progression.purchaseUpgrade(economy, node).status, PurchaseStatus::MaxLevel);
        CHECK_EQ(economy.totalCoins(), 0);
    }

    TEST_CASE("invalid infinite curves are rejected without replacing the loaded catalog")
    {
        const auto original = infiniteFixture();
        for (const auto& replacement : std::vector<std::pair<std::string, std::string>>{
            {"\"infinite\"", "\"unknown\""}, {"\"costIncrement\": 5", "\"costIncrement\": -1"},
            {"\"costIncrement\": 5,", ""}, {"\"growth\": {\"type\": \"linear\", \"value\": 2}", "\"unused\": 0"},
            {"\"type\": \"exponential\", \"value\": 0.9", "\"type\": \"exponential\", \"value\": 0"},
            {"\"type\": \"exponential\", \"value\": 0.9", "\"type\": \"linear\", \"value\": -0.1"}})
        {
            auto json = original;
            const auto at = json.find(replacement.first);
            REQUIRE_NE(at, std::string::npos);
            json.replace(at, replacement.first.size(), replacement.second);
            std::vector<UpgradeDefinition> nodes;
            REQUIRE(parseUpgradeCatalog(original, nodes));
            std::string error;
            CHECK_FALSE(parseUpgradeCatalog(json, nodes, &error));
            CHECK_FALSE(error.empty());
            CHECK_EQ(nodes.front().key, "training");
        }
    }
}

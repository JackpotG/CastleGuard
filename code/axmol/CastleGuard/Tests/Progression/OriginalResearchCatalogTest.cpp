#include "Progression/GameData.h"
#include "Progression/PlayerSaveStore.h"
#include "doctest/doctest.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <map>

namespace {
std::vector<UpgradeDefinition> originalNodes()
{
    std::ifstream input(std::filesystem::path(__FILE__).parent_path().parent_path().parent_path() / "Content/config/upgrades.json");
    std::ostringstream text; text<<input.rdbuf(); std::vector<UpgradeDefinition> nodes;
    REQUIRE(parseUpgradeCatalog(text.str(),nodes)); return nodes;
}
struct ResearchStorage : PlayerSaveStorage {
    std::map<std::string,int> values;
    int read(const char* key,int fallback) const override { const auto it=values.find(key);return it==values.end()?fallback:it->second; }
    void write(const char* key,int value) override { values[key]=value; }
    std::map<std::string, std::string> texts;
    std::string readText(const char* key) const override { const auto it = texts.find(key); return it == texts.end() ? "" : it->second; }
    void writeText(const char* key, const std::string& value) override { texts[key] = value; }
    void flush() override {}
};
}
TEST_SUITE("OriginalResearchCatalog")
{
    TEST_CASE("all twenty four nodes enforce gates, funds and finite caps without failed charges")
    {
        const auto nodes=originalNodes(); REQUIRE_EQ(nodes.size(),24);
        for (const auto& node:nodes)
        {
            INFO(node.key);
            ProgressionModel progress; EconomyModel wallet(1000000000,1000000000);
            const auto requirements=upgradeRequirements(node);
            if (!requirements.empty())
            {
                for (const auto& r:requirements) progress.setUpgradeLevel(r.id,r.level);
                progress.setUpgradeLevel(requirements.back().id,requirements.back().level-1);
                CHECK_EQ(progress.purchaseUpgrade(wallet,node).status,PurchaseStatus::PrerequisiteLocked);
                CHECK_EQ(wallet.totalCoins(),1000000000); CHECK_EQ(wallet.totalCrystals(),1000000000);
                progress.setUpgradeLevel(requirements.back().id,requirements.back().level);
            }
            EconomyModel empty;
            CHECK_EQ(progress.purchaseUpgrade(empty,node).status,PurchaseStatus::InsufficientFunds);
            for (int level=0;level<node.maxLevel();++level) REQUIRE(progress.purchaseUpgrade(wallet,node).purchased());
            const int coins=wallet.totalCoins(),crystals=wallet.totalCrystals();
            CHECK_EQ(progress.purchaseUpgrade(wallet,node).status,PurchaseStatus::MaxLevel);
            CHECK_EQ(wallet.totalCoins(),coins); CHECK_EQ(wallet.totalCrystals(),crystals);
        }
    }
    TEST_CASE("documented panel anchors remain exact")
    {
        const auto nodes=originalNodes();
        const auto effect=[&](const char* id,int level,int index=0) {
            const auto it=std::find_if(nodes.begin(),nodes.end(),[&](const auto& n){return n.key==id;});
            REQUIRE(it!=nodes.end());return it->effectValueAtLevel(it->effects[index],level);
        };
        CHECK_EQ(effect("arrow_damage",205),840);
        CHECK_EQ(effect("fire_rate",30),75);
        CHECK_EQ(effect("mana_research",1),100); CHECK_EQ(effect("mana_research",2),120); CHECK_EQ(effect("mana_research",30),490);
        CHECK_EQ(effect("magic_power",99),535); CHECK_EQ(effect("burn",99),515);
        CHECK_EQ(effect("splash",20),doctest::Approx(1.05)); CHECK_EQ(effect("entangling_lava",20),.5f);
        CHECK_EQ(effect("multi_shot",12),4);CHECK_EQ(effect("multi_shot",13),5);
        CHECK_EQ(effect("multi_shot",12,1),.75f);CHECK_EQ(effect("multi_shot",30,1),1.03f);
    }
    TEST_CASE("castle facilities require a purchase before their configured size takes effect")
    {
        const auto nodes = originalNodes();
        const auto attributes = defaultUpgradeAttributes();
        ProgressionModel progress;
        EconomyModel wallet(0, 1000);
        const auto checkFacility = [&](const char* nodeKey, const char* attributeKey,
                                       std::initializer_list<float> builtValues) {
            const auto node = std::find_if(nodes.begin(), nodes.end(),
                [&](const auto& item) { return item.key == nodeKey; });
            const auto attr = std::find_if(attributes.begin(), attributes.end(),
                [&](const auto& item) { return item.key == attributeKey; });
            REQUIRE(node != nodes.end());
            REQUIRE(attr != attributes.end());
            for (const auto& requirement : upgradeRequirements(*node))
                progress.setUpgradeLevel(requirement.id, requirement.level);
            CHECK_EQ(evaluateUpgradeAttribute(*attr, nodes, progress), 0);

            auto positiveBase = *attr;
            positiveBase.baseValue = *builtValues.begin();
            CHECK_EQ(evaluateUpgradeAttribute(positiveBase, {}, progress), 0);
            for (float value : builtValues)
            {
                REQUIRE(progress.purchaseUpgrade(wallet, *node).purchased());
                CHECK_EQ(evaluateUpgradeAttribute(*attr, nodes, progress), value);
            }
        };
        checkFacility("magic_tower", "magic_tower_count", {1, 2});
        checkFacility("lava_moat", "lava_width", {40, 80, 120});
    }
    TEST_CASE("v5 migration retains levels, converts learned spells, refunds removed nodes only once")
    {
        const auto nodes=originalNodes(); ResearchStorage storage;
        storage.values={{"cg.save.version",5},{"cg.save.coins",100},{"cg.save.crystals",10},
            {"cg.save.upgrade.arrow_damage",5},{"cg.save.upgrade.wall_armor",2},{"cg.save.upgrade.mana_flow",1},
            {"cg.save.skill.freeze",1},{"cg.save.skill.arrow_rain",1}};
        PlayerSaveStore store(storage);std::array<SkillDefinition,4> skills{};
        auto saved=store.load(nodes,skills);
        CHECK_EQ(saved.coins,165);CHECK_EQ(saved.crystals,13);
        for(size_t i=0;i<nodes.size();++i) {
            if(nodes[i].key=="arrow_damage") CHECK_EQ(saved.upgradeLevels[i],5);
            if(nodes[i].key=="glacial_spike") CHECK_EQ(saved.upgradeLevels[i],1);
            if(nodes[i].key=="fireball" || nodes[i].key=="mana_research") CHECK_EQ(saved.upgradeLevels[i],1);
        }
        saved.experience=1234;
        saved.researchLoadout={ResearchSpellId::GlacialSpike,ResearchSpellId::Fireball,ResearchSpellId::None};
        store.save(saved,nodes,skills);
        auto reordered=nodes;std::reverse(reordered.begin(),reordered.end());
        const auto again=store.load(reordered,skills);
        CHECK_EQ(again.coins,165);CHECK_EQ(again.crystals,13);CHECK_EQ(again.experience,1234);
        CHECK(again.researchLoadout==saved.researchLoadout);
        for(size_t i=0;i<reordered.size();++i) if(reordered[i].key=="arrow_damage") CHECK_EQ(again.upgradeLevels[i],5);
        CHECK_EQ(storage.values["cg.save.upgrade.wall_armor"],2);
    }
}

#include "Battle/MonsterBalance.h"
#include "Battle/MonsterGuard.h"
#include "Battle/SkillResources.h"
#include "Campaign/CampaignCatalog.h"
#include "Progression/GameData.h"

#include "axmol.h"
#include "doctest/doctest.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace
{
constexpr int BOSS_STAGE = 25;
constexpr SpellPoint TARGET{150, 350};

// 只读游戏目录。各路线独立从初始等级和空钱包起步，不碰玩家存档。
struct FirstBossRoute
{
    const GameData& catalog = GameData::getInstance();
    EconomyModel wallet;
    ProgressionModel research;
    ResearchSpellLoadout loadout;
    MonsterParameters boss;
    int budget = 0;

    FirstBossRoute()
    {
        const auto& campaign = CampaignCatalog::shared().campaign();
        REQUIRE_GE(campaign.levels().size(), BOSS_STAGE);
        CampaignProgressionModel progress(campaign.levelIds());
        for (int stage = 1; stage < BOSS_STAGE; ++stage)
        {
            const int reward = campaign.levels()[stage - 1].clearCrystals;
            wallet.startRun();
            const auto result = wallet.settle(true, reward);
            REQUIRE(result.committed);
            REQUIRE_EQ(result.crystalsEarned, reward);
            REQUIRE(progress.completeStage(stage, false));
            budget += reward;
        }
        REQUIRE_EQ(progress.nextStage(), BOSS_STAGE);
        REQUIRE_EQ(wallet.totalCrystals(), budget);

        const auto& level = campaign.levels()[BOSS_STAGE - 1];
        REQUIRE_EQ(level.presence, Attendance::Boss);
        MonsterBalance balance;
        REQUIRE(balance.loadFromJson(ax::FileUtils::getInstance()->getStringFromFile("config/monsters.json")));
        boss = balance.parametersForLevel(MonsterType::Boss, &level, catalog.enemyHealthMultiplier());
        REQUIRE_GT(boss.maxHp, 0);
        for (const auto& node : catalog.upgradeDefinitions())
            research.setUpgradeLevel(node.id, node.initialLevel);
        restoreSlots();
    }

    void restoreSlots()
    {
        std::vector<ResearchSpellId> learned;
        for (const auto& node : catalog.upgradeDefinitions())
            if (node.spell.present() && research.upgradeLevel(node.id) > 0)
                learned.push_back(node.spell.id);
        loadout.restore(loadout.slots(), learned);
    }

    bool buy(const UpgradeDefinition& node)
    {
        const int level = research.upgradeLevel(node.id);
        if (!node.canUpgrade(level)) return false;
        const int before = wallet.totalCrystals();
        const int cost = node.costAtLevel(level);
        const auto result = research.purchaseUpgrade(wallet, node, BOSS_STAGE);
        REQUIRE_EQ(result.currency, Currency::Crystals);
        REQUIRE_EQ(result.cost, cost);
        if (before < cost)
        {
            CHECK_EQ(result.status, PurchaseStatus::InsufficientFunds);
            CHECK_EQ(research.upgradeLevel(node.id), level);
            CHECK_EQ(wallet.totalCrystals(), before);
            return false;
        }
        REQUIRE(result.purchased());
        REQUIRE_EQ(research.upgradeLevel(node.id), level + 1);
        REQUIRE_EQ(wallet.totalCrystals(), before - cost);
        restoreSlots();
        return true;
    }

    const UpgradeDefinition& unlock(ResearchSpellId spell, ResearchSpellId prerequisite)
    {
        const auto* node = catalog.researchSpell(spell);
        REQUIRE(node);
        const auto requirements = upgradeRequirements(*node);
        REQUIRE_EQ(requirements.size(), 1);
        const auto& first = catalog.upgradeDefinition(requirements.front().id);
        REQUIRE_EQ(first.spell.id, prerequisite);
        REQUIRE_EQ(research.purchaseUpgrade(wallet, *node, BOSS_STAGE).status, PurchaseStatus::PrerequisiteLocked);
        CHECK_EQ(wallet.totalCrystals(), budget);
        CHECK_EQ(loadout.slotOf(spell), -1);
        while (research.upgradeLevel(first.id) < requirements.front().level)
            REQUIRE(buy(first));
        REQUIRE_GE(loadout.slotOf(prerequisite), 0);
        REQUIRE(buy(*node));
        return *node;
    }

    float attribute(const char* key) const
    {
        const auto& attributes = catalog.upgradeAttributes();
        const auto it = std::find_if(attributes.begin(), attributes.end(),
                                     [key](const auto& attr) { return attr.key == key; });
        REQUIRE(it != attributes.end());
        return evaluateUpgradeAttribute(*it, catalog.upgradeDefinitions(), research);
    }

    // 每次独立从满蓝、无冷却开始，按配表时刻逐段取出同一次施法的命中。
    std::vector<SpellBurst> cast(const UpgradeDefinition& node) const
    {
        const auto id = node.spell.id;
        const int slot = loadout.slotOf(id);
        REQUIRE_GE(slot, 0);
        const auto& stats = node.spell.at(research.upgradeLevel(node.id));
        std::array<float, SkillResources::COUNT> costs{}, cooldowns{};
        costs[slot] = stats.mana;
        cooldowns[slot] = stats.cooldown;
        SkillResources resources;
        resources.configure(attribute("mana_capacity"), costs, cooldowns);
        resources.reset(0);
        const float multiplier = attribute("spell_efficiency");
        REQUIRE(resources.spend(slot, multiplier));
        CHECK_FALSE(resources.spend(slot, multiplier));
        CHECK_EQ(resources.mana(), doctest::Approx(resources.maximumMana() - stats.mana * multiplier));

        ResearchSpellCasts casts;
        REQUIRE(casts.schedule(id, stats, TARGET));
        std::vector<SpellBurst> hits;
        for (int i = 0; i < stats.pulses; ++i)
        {
            const float delay = i == 0 ? stats.castDelay : stats.pulseInterval;
            if (delay > 0) CHECK(casts.advance(delay * .5f).empty());
            const auto due = casts.advance(delay * .5f);
            REQUIRE_EQ(due.size(), 1);
            CHECK_EQ(due.front().id, id);
            CHECK_EQ(due.front().directDamage(), std::ceil(stats.damage));
            hits.push_back(due.front());
        }
        CHECK(casts.advance(stats.pulseInterval).empty());
        return hits;
    }

    // 对照只算直伤，不把燃烧、箭矢或法塔的输出归到命中瞬间。
    float directHits(const std::vector<SpellBurst>& hits, bool moveAfterFirst = false) const
    {
        MonsterGuard guard;
        guard.reset(MonsterType::Boss, boss.guardHits);
        float hp = boss.maxHp;
        for (size_t i = 0; i < hits.size() && hp > 0; ++i)
        {
            const auto& hit = hits[i];
            const bool moved = moveAfterFirst && i > 0;
            const SpellPoint outside{TARGET.x + hit.stats.radius + 1, TARGET.y};
            const bool covered = hit.covers(moved ? outside : TARGET);
            CHECK_EQ(covered, !moved);
            if (!covered) continue;
            REQUIRE_FALSE(guard.intercept(DamageKind::Magic, false, hit.source).blocked);
            const auto result = resolveCombatDamage(hp, hit.directDamage(), 0, boss.abilities.reflection(), DamageKind::Magic);
            CHECK_EQ(result.applied, std::min(hp, static_cast<float>(hit.directDamage())));
            CHECK_EQ(result.remainingHealth, std::max(0.0f, hp - hit.directDamage()));
            hp = result.remainingHealth;
        }
        return hp;
    }
};
}

TEST_SUITE("CampaignBossSpell")
{
    TEST_CASE("starter fireball hits after its delay and leaves the full-health boss alive")
    {
        FirstBossRoute route;
        const auto* fireball = route.catalog.researchSpell(ResearchSpellId::Fireball);
        REQUIRE(fireball);
        const auto hits = route.cast(*fireball);
        REQUIRE_EQ(hits.size(), 1);
        CHECK_GT(hits.front().stats.castDelay, 0);
        const float hp = route.directHits(hits);
        CHECK_GT(hp, 0);
        CHECK_EQ(route.wallet.totalCrystals(), route.budget);
        MESSAGE("[BossBattle][Test] stage=", BOSS_STAGE, " fireball boss=", route.boss.maxHp,
                " direct=", hits.front().directDamage(), " remaining=", hp);
    }

    TEST_CASE("each affordable frost nova rank deals its own damage against a fresh boss")
    {
        FirstBossRoute route;
        const auto& nova = route.unlock(ResearchSpellId::FrostNova, ResearchSpellId::GlacialSpike);
        do
        {
            const auto hits = route.cast(nova);
            REQUIRE_EQ(hits.size(), 1);
            const float hp = route.directHits(hits);
            MESSAGE("[BossBattle][Test] stage=", BOSS_STAGE, " frost nova rank=", route.research.upgradeLevel(nova.id),
                    " crystals spent=", route.budget - route.wallet.totalCrystals(), "/", route.budget,
                    " boss=", route.boss.maxHp, " direct=", hits.front().directDamage(), " remaining=", hp);
        } while (route.buy(nova));
    }

    TEST_CASE("one entry-level meteor cast resolves each pulse separately")
    {
        FirstBossRoute route;
        const auto& meteor = route.unlock(ResearchSpellId::Meteor, ResearchSpellId::Fireball);
        const auto hits = route.cast(meteor);
        REQUIRE_GT(hits.size(), 1);
        const float hp = route.directHits(hits);
        const float movedHp = route.directHits(hits, true);
        CHECK_EQ(movedHp, std::max(0.0f, route.boss.maxHp - hits.front().directDamage()));
        if (movedHp > 0) CHECK_GT(movedHp, hp);
        MESSAGE("[BossBattle][Test] stage=", BOSS_STAGE, " meteor crystals spent=",
                route.budget - route.wallet.totalCrystals(), "/", route.budget,
                " boss=", route.boss.maxHp, " direct per pulse=", hits.front().directDamage(),
                " pulses=", hits.size(), " stationary=", hp, " moved after first=", movedHp);
    }

    TEST_CASE("fixture includes the circle edge and caps a rounded hit at remaining health")
    {
        SpellLevel stats;
        stats.radius = 5;
        stats.damage = 10.125f;
        const SpellBurst hit{ResearchSpellId::FrostNova, stats, {10, 20}};
        CHECK(hit.covers({10, 20}));
        CHECK(hit.covers({13, 24}));
        CHECK_FALSE(hit.covers({14, 24}));
        REQUIRE_EQ(hit.directDamage(), 11);
        CHECK_EQ(resolveCombatDamage(12, hit.directDamage(), 0, {}, DamageKind::Magic).remainingHealth, 1);
        CHECK_EQ(resolveCombatDamage(11, hit.directDamage(), 0, {}, DamageKind::Magic).remainingHealth, 0);
        CHECK_EQ(resolveCombatDamage(9, hit.directDamage(), 0, {}, DamageKind::Magic).applied, 9);
    }
}

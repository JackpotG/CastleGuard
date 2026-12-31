#include "Progression/GameData.h"
#include "Progression/PlayerSaveStore.h"
#include "Campaign/CampaignCatalog.h"
#include "Progression/SaturatingInt.h"

#include "axmol.h"
#include "rapidjson/document.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <set>
#include <utility>

namespace
{
constexpr const char* CATALOG_PATH = "config/upgrades.json";
constexpr bool FIRST_CLEAR_LOOT_ENABLED = CG_CAMPAIGN_FIRST_CLEAR_LOOT;
}
GameData& GameData::getInstance()
{
    static GameData instance;
    return instance;
}

GameData::GameData()
{
    loadCatalog();
    load();
}

void GameData::loadCatalog()
{
    _upgrades = {
        UpgradeDefinition{UpgradeId::ArrowDamage, "arrow_damage", "力量", "提高每支箭的基础伤害", Currency::Coins,
                          {8, 18, 34, 58, 90}, {1, 2, 3, 4, 5, 6}, UpgradeId::None, 0, 0, 0.32f, UpgradeTrack::Bow},
        UpgradeDefinition{UpgradeId::FireRate, "fire_rate", "敏捷", "缩短两次射击的间隔", Currency::Coins,
                          {10, 22, 40, 65, 100},
                          {1.0f, 0.9166667f, 0.8333333f, 0.7611111f, 0.6944444f, 0.6388889f},
                          UpgradeId::None, 0, 0, 0.76f, UpgradeTrack::Bow},
        UpgradeDefinition{UpgradeId::MultiShot, "multi_shot", "多重箭", "一次射出更多箭矢", Currency::Coins,
                          {45, 120}, {1, 2, 3}, UpgradeId::FireRate, 2, 1, 0.76f, UpgradeTrack::Bow},
        UpgradeDefinition{UpgradeId::WallHealth, "wall_health", "坚固城墙", "提高每局城墙生命上限", Currency::Coins,
                          {12, 26, 45, 70, 105}, {100, 120, 140, 160, 180, 200}},
        UpgradeDefinition{UpgradeId::HeavyStrike, "heavy_strike", "强力一击", "增强箭矢命中时推开敌人的距离", Currency::Crystals,
                          {4}, {0, 72}, UpgradeId::ArrowDamage, 5, 1, 0.45f, UpgradeTrack::Bow},
        UpgradeDefinition{UpgradeId::Precision, "precision", "鹰眼", "箭矢获得暴击概率", Currency::Crystals,
                          {3}, {0, 0.12f}, UpgradeId::ArrowDamage, 3, 1, 0.19f, UpgradeTrack::Bow},
        UpgradeDefinition{UpgradeId::ManaFlow, "mana_flow", "法力回路", "每秒额外回复法力", Currency::Crystals,
                          {3}, {0, 1.5f}, UpgradeId::None, 0, 0, 0.27f, UpgradeTrack::Magic},
        UpgradeDefinition{UpgradeId::WallArmor, "wall_armor", "城墙护甲", "每次受击减少伤害", Currency::Coins,
                          {20, 45, 80}, {0, 1, 2, 3}},
        UpgradeDefinition{UpgradeId::SpellEfficiency, "spell_efficiency", "奥术专注", "降低施放法术所需法力", Currency::Coins,
                          {18, 42, 80}, {1.0f, 0.9f, 0.8f, 0.7f}, UpgradeId::None, 0, 0, 0.73f,
                          UpgradeTrack::Magic},
    };
    _upgrades[static_cast<size_t>(UpgradeId::HeavyStrike)].lockedDescription =
        "研习击退技巧，让箭矢命中时能够推开敌人";
    _skills = {
        SkillDefinition{SkillId::Fireball, "fireball", "火球", "范围爆炸伤害", 0, false, 3,
                        0, 0.5f, SkillId::Count},
        SkillDefinition{SkillId::Freeze, "freeze", "冰冻", "范围减速控制", 0, false, 4,
                        1, 0.27f, SkillId::Fireball},
        SkillDefinition{SkillId::ArrowRain, "arrow_rain", "箭雨", "持续覆盖一片区域", 0, false, 5,
                        2, 0.27f, SkillId::Freeze},
        SkillDefinition{SkillId::Lightning, "lightning", "闪电", "点杀主目标并麻痹周围敌人", 5, false, 0,
                        1, 0.73f, SkillId::Fireball},
    };

    _attributes = defaultUpgradeAttributes();
    if (!parseUpgradeAttributes(ax::FileUtils::getInstance()->getStringFromFile("config/upgrade-attributes.json"), _attributes))
        AXLOGW("[Progression][Research] invalid attribute schema, using built-in defaults");
    for (auto& definition : _upgrades)
        definition.effects = {{definition.key, "set", definition.values}};
    migrateLegacyUpgradeLayout(_upgrades);

    const std::string text = ax::FileUtils::getInstance()->getStringFromFile(CATALOG_PATH);
    rapidjson::Document doc;
    doc.Parse(text.c_str());
    if (text.empty() || doc.HasParseError() || !doc.IsObject())
    {
        AXLOGW("[Progression][Research] config invalid, using built-in catalog: {}", CATALOG_PATH);
        return;
    }

    if (doc.HasMember("experience") && !parseExperienceRules(doc["experience"], _experienceRules))
        AXLOGW("[Progression] invalid experience rules; using defaults");
    if (doc.HasMember("enemyHealthMultiplier") && doc["enemyHealthMultiplier"].IsNumber())
    {
        const float scale = doc["enemyHealthMultiplier"].GetFloat();
        if (std::isfinite(scale) && scale >= .01f && scale <= 1000) _enemyHealthMultiplier = scale;
    }
    std::string upgradeError;
    if (!parseUpgradeCatalog(text, _upgrades, &upgradeError, _attributes))
        AXLOGW("[Progression][Research] invalid upgrade tree: {}, using built-in defaults", upgradeError);

    if (!parseSkillCatalog(text, _skills))
        AXLOGW("[Progression][Research] invalid skill tree, using built-in defaults");
    AXLOGI("[Progression][Research] catalog loaded: {} upgrades, {} skills", _upgrades.size(), _skills.size());
}

void GameData::load()
{
    const auto& catalog = CampaignCatalog::shared().campaign();
    const auto snapshot = PlayerSaveStore(platformPlayerSaveStorage()).load(
        _upgrades, _skills, std::max(50, static_cast<int>(catalog.levels().size())));
    _economy = EconomyModel(snapshot.coins, snapshot.crystals);
    _campaign = CampaignProgressionModel(catalog.levelIds(), snapshot.campaign);
    // v8 之前没有图鉴记录：已通关关卡里出现过的怪物视为已收录，老玩家打开手记不会一片空白。
    _codex = snapshot.version >= 8 ? snapshot.codex
                                   : CollectionModel::backfill(_campaign.state().cleared, catalog.levels());
    loadTower(snapshot.oath);
    _wallKitStock = snapshot.wallKitStock;
    _manaCharmStock = snapshot.manaCharmStock;
    _experience = ExperienceModel(snapshot.experience, _experienceRules);
    _progression = ProgressionModel();
    for (size_t i = 0; i < _upgrades.size(); ++i)
        _progression.setUpgradeLevel(_upgrades[i].id, snapshot.upgradeLevels[i]);
    for (const auto& definition : _skills)
        _progression.setSkillUnlocked(definition.id, snapshot.skillUnlocked[static_cast<size_t>(definition.id)]);
    _researchLoadout.restore(snapshot.researchLoadout, learnedResearchSpells());
    AXLOGI("[Progression][Save] loaded: version={}, highestClearedStage={}, highestRewardedStage={}, "
           "coins={}, crystals={}", snapshot.version, _campaign.highestClearedStage(),
           _campaign.highestRewardedStage(), _economy.totalCoins(), _economy.totalCrystals());
    if (snapshot.version >= 7 && snapshot.oath != _tower.encode()) save();
    if (snapshot.version < 7)
    {
        AXLOGI("[Campaign][Save] migrated from v{}: current={}, clears={}", snapshot.version,
               _campaign.state().currentLevelId, _campaign.state().cleared.size());
        save();
    }
    else if (snapshot.version < 8)
    {
        AXLOGI("[Campaign][Save] migrated from v{}: codex backfilled, seen={}, collected={}", snapshot.version,
               _codex.seen.size(), _codex.collected.size());
        save();
    }
    if (!FIRST_CLEAR_LOOT_ENABLED)
    {
        // Preserve rewards already owed by older builds without opening a choice panel.
        while (const int stage = _campaign.pendingRewardStage())
            claimCampaignReward(stage, CampaignRewardId::SupplyCrate);
    }
}

void GameData::save() const
{
    PlayerSaveSnapshot snapshot;
    snapshot.oath = _tower.encode();
    snapshot.experience = _experience.total();
    snapshot.researchLoadout = _researchLoadout.slots();
    snapshot.coins = _economy.totalCoins();
    snapshot.crystals = _economy.totalCrystals();
    snapshot.highestClearedStage = _campaign.highestClearedStage();
    snapshot.highestRewardedStage = _campaign.highestRewardedStage();
    snapshot.campaign = _campaign.state();
    snapshot.codex = _codex;
    snapshot.wallKitStock = _wallKitStock;
    snapshot.manaCharmStock = _manaCharmStock;
    snapshot.upgradeLevels.reserve(_upgrades.size());
    for (const auto& definition : _upgrades)
        snapshot.upgradeLevels.push_back(_progression.upgradeLevel(definition.id));
    for (const auto& definition : _skills)
        snapshot.skillUnlocked[static_cast<size_t>(definition.id)] = _progression.isSkillUnlocked(definition.id);
    if (!PlayerSaveStore(platformPlayerSaveStorage()).save(snapshot, _upgrades, _skills)) return;
    AXLOGI("[Progression][Save] committed: highestClearedStage={}, highestRewardedStage={}, coins={}, "
           "crystals={}", _campaign.highestClearedStage(), _campaign.highestRewardedStage(),
           _economy.totalCoins(), _economy.totalCrystals());
}

const UpgradeDefinition& GameData::upgradeDefinition(UpgradeId id) const
{
    static const UpgradeDefinition invalid{UpgradeId::None};
    const size_t index = static_cast<size_t>(id);
    return index < _upgrades.size() ? _upgrades[index] : invalid;
}

const SkillDefinition& GameData::skillDefinition(SkillId id) const
{
    const size_t index = std::min(static_cast<size_t>(id), _skills.size() - 1);
    return _skills[index];
}

int GameData::upgradeLevel(UpgradeId id) const
{
    return _progression.upgradeLevel(id);
}

bool GameData::upgradePrerequisiteMet(UpgradeId id) const
{
    return _progression.meetsUpgradePrerequisite(upgradeDefinition(id), _campaign.highestClearedStage() + 1);
}

bool GameData::skillPrerequisiteMet(SkillId id) const
{
    return _progression.meetsSkillPrerequisites(skillDefinition(id));
}

bool GameData::isSkillUnlocked(SkillId id) const
{
    return _progression.isSkillUnlocked(id);
}

PurchaseResult GameData::purchaseUpgrade(UpgradeId id)
{
    auto result = _progression.purchaseUpgrade(_economy, upgradeDefinition(id), _campaign.highestClearedStage() + 1);
    if (result.purchased())
    {
        restoreResearchLoadout();
        save();
        AXLOGI("[Progression][Research] upgrade purchased: key={}, level={}, cost={}", upgradeDefinition(id).key,
               upgradeLevel(id), result.cost);
    }
    return result;
}

PurchaseResult GameData::unlockSkill(SkillId id)
{
    auto result = _progression.unlockSkill(_economy, skillDefinition(id));
    if (result.purchased())
    {
        save();
        AXLOGI("[Progression][Research] skill unlocked: key={}, cost={}", skillDefinition(id).key, result.cost);
    }
    return result;
}

CampaignRewardContext GameData::campaignRewardContext(int stage) const
{
    CampaignRewardContext context;
    context.stage = std::max(1, stage);
    return context;
}

bool GameData::claimCampaignReward(int stage, CampaignRewardId id)
{
    if (id >= CampaignRewardId::Count || !_campaign.claimRewardStage(stage))
    {
        AXLOGW("[GameModes][CampaignReward] claim rejected: stage={}, pending={}", stage,
               _campaign.pendingRewardStage());
        return false;
    }

    const auto grant = CampaignRewardModel::grant(id, stage);
    _economy.grantCoins(grant.coins);
    _economy.grantCrystals(grant.crystals);
    _wallKitStock = addClamped(_wallKitStock, grant.wallKits);
    _manaCharmStock = addClamped(_manaCharmStock, grant.manaCharms);
    save();
    AXLOGI("[CampaignBalance][Reward] claimed: stage={}, reward={}, coins={}, crystals={}, wallKits={}, manaCharms={}",
           stage, CampaignRewardModel::definition(id).key, grant.coins, grant.crystals,
           grant.wallKits, grant.manaCharms);
    return true;
}

CampaignBattleSupplies GameData::consumeCampaignSupplies()
{
    CampaignBattleSupplies result{_wallKitStock > 0, _manaCharmStock > 0};
    if (result.wallKit) --_wallKitStock;
    if (result.manaCharm) --_manaCharmStock;
    if (result.wallKit || result.manaCharm)
    {
        save();
        AXLOGI("[CampaignBalance][Supply] consumed: wallKit={}, manaCharm={}, stock={}/{}",
               result.wallKit, result.manaCharm, _wallKitStock, _manaCharmStock);
    }
    return result;
}

std::vector<SkillId> GameData::beginStage(int stage)
{
    if (usesResearchTree()) return {};
    auto unlocked = _progression.unlockSkillsForStage(stage, _skills);
    if (!unlocked.empty())
    {
        save();
        for (const auto id : unlocked)
        {
            AXLOGI("[Campaign] stage milestone unlocked skill: stage={}, key={}", stage,
                   skillDefinition(id).key);
        }
    }
    return unlocked;
}

bool GameData::usesResearchTree() const
{
    return std::any_of(_upgrades.begin(), _upgrades.end(), [](const auto& node) { return node.spell.present(); });
}
std::vector<ResearchSpellId> GameData::learnedResearchSpells() const
{
    std::vector<ResearchSpellId> learned;
    for (const auto& node : _upgrades)
        if (node.spell.present() && upgradeLevel(node.id) > 0) learned.push_back(node.spell.id);
    return learned;
}
const UpgradeDefinition* GameData::researchSpell(ResearchSpellId id) const
{
    const auto found = std::find_if(_upgrades.begin(), _upgrades.end(), [id](const auto& node) { return node.spell.id == id && node.spell.present(); });
    return found == _upgrades.end() ? nullptr : &*found;
}
SpellLevel GameData::researchSpellStats(ResearchSpellId id) const
{
    const auto* node = researchSpell(id);
    return node ? node->spell.at(upgradeLevel(node->id)) : SpellLevel{};
}
void GameData::restoreResearchLoadout()
{
    _researchLoadout.restore(_researchLoadout.slots(), learnedResearchSpells());
}
bool GameData::equipResearchSpell(ResearchSpellId id, int slot)
{
    if (!_researchLoadout.equip(id, slot, learnedResearchSpells())) return false;
    save();
    AXLOGI("[Progression] equipped spell: key={}, slot={}", researchSpellKey(id), slot + 1);
    return true;
}
float GameData::attributeValue(const std::string& key) const
{
    const auto found = std::find_if(_attributes.begin(), _attributes.end(), [&](const auto& attribute) { return attribute.key == key; });
    return found == _attributes.end() ? 0 : evaluateUpgradeAttribute(*found, _upgrades, _progression);
}
CastleDefenseStats GameData::castleDefenseStats() const
{
    // Keep the attribute IDs from the former splash upgrade so old tables remain readable.
    const float retargetWidth = attributeValue("magic_splash_radius") * (1.0f + attributeValue("magic_splash_ratio"));
    return {static_cast<int>(attributeValue("magic_tower_count")), attributeValue("magic_tower_damage"),
        attributeValue("magic_tower_interval"), attributeValue("magic_bolt_speed"), retargetWidth,
        attributeValue("lava_width"), attributeValue("lava_damage"), attributeValue("lava_slow")};
}

float GameData::upgradeValue(UpgradeId id) const
{
    const auto index = static_cast<size_t>(id);
    return index < _attributes.size() ? evaluateUpgradeAttribute(_attributes[index], _upgrades, _progression) : 0;
}

int GameData::arrowDamage() const
{
    return static_cast<int>(std::lround(upgradeValue(UpgradeId::ArrowDamage)));
}

float GameData::fireIntervalMultiplier() const
{
    return upgradeValue(UpgradeId::FireRate);
}

int GameData::multiShotCount() const
{
    return static_cast<int>(std::lround(upgradeValue(UpgradeId::MultiShot)));
}

int GameData::wallMaxHealth() const
{
    return static_cast<int>(std::lround(upgradeValue(UpgradeId::WallHealth)));
}

int GameData::wallArmor() const
{
    return static_cast<int>(std::lround(upgradeValue(UpgradeId::WallArmor)));
}

DamageReflection GameData::wallReflection() const
{
    return wallAbilities().reflection();
}

CombatAbilities GameData::wallAbilities() const
{
    return evaluateUpgradeAbilities(_attributes, _upgrades, _progression);
}

float GameData::knockbackDistance() const
{
    return upgradeLevel(UpgradeId::HeavyStrike) > 0 ? upgradeValue(UpgradeId::HeavyStrike) : 0.0f;
}

float GameData::criticalChance() const
{
    return upgradeValue(UpgradeId::Precision);
}

float GameData::manaRegenBonus() const
{
    return upgradeValue(UpgradeId::ManaFlow);
}

float GameData::spellManaCostMultiplier() const
{
    return upgradeValue(UpgradeId::SpellEfficiency);
}

#if CG_DEBUG_TOOLS
DebugPlayerData GameData::debugPlayerData() const
{
    DebugPlayerData result;
    result.coins               = _economy.totalCoins();
    result.crystals            = _economy.totalCrystals();
    result.highestClearedStage = _campaign.highestClearedStage();
    result.highestRewardedStage = _campaign.highestRewardedStage();
    result.wallKitStock = _wallKitStock;
    result.manaCharmStock = _manaCharmStock;
    result.upgradeLevels.resize(_upgrades.size());
    for (size_t i = 0; i < result.upgradeLevels.size(); ++i)
    {
        result.upgradeLevels[i] = _progression.upgradeLevel(static_cast<UpgradeId>(i));
    }
    for (size_t i = 0; i < result.skillUnlocked.size(); ++i)
    {
        result.skillUnlocked[i] = _progression.isSkillUnlocked(static_cast<SkillId>(i));
    }
    return result;
}

void GameData::debugApplyPlayerData(const DebugPlayerData& data)
{
    _economy.debugSetBalances(data.coins, data.crystals);
    if (data.highestClearedStage != _campaign.highestClearedStage())
        _campaign.setHighestClearedStage(data.highestClearedStage);
    const int rewarded = FIRST_CLEAR_LOOT_ENABLED ? data.highestRewardedStage : data.highestClearedStage;
    if (rewarded != _campaign.highestRewardedStage()) _campaign.setHighestRewardedStage(rewarded);
    _wallKitStock = std::max(0, data.wallKitStock);
    _manaCharmStock = std::max(0, data.manaCharmStock);
    for (size_t i = 0; i < std::min(data.upgradeLevels.size(), _upgrades.size()); ++i)
    {
        const auto id         = static_cast<UpgradeId>(i);
        const int safeLevel   = upgradeDefinition(id).clampLevel(data.upgradeLevels[i]);
        _progression.setUpgradeLevel(id, safeLevel);
    }
    for (size_t i = 0; i < data.skillUnlocked.size(); ++i)
    {
        _progression.setSkillUnlocked(static_cast<SkillId>(i), data.skillUnlocked[i]);
    }
    restoreResearchLoadout();
    save();
    AXLOGI("[Progression][Sandbox] player data applied: coins={}, crystals={}, highestClearedStage={}, "
           "highestRewardedStage={}, arrowDamage={}, multiShot={}, wallHP={}",
           _economy.totalCoins(), _economy.totalCrystals(), _campaign.highestClearedStage(),
           _campaign.highestRewardedStage(), arrowDamage(), multiShotCount(), wallMaxHealth());
}

void GameData::debugResetPlayerData()
{
    // 清档也要丢弃未结算的击杀和检查点，不能让旧战局向新档入账。
    _economy = EconomyModel();
    _campaign = CampaignProgressionModel(CampaignCatalog::shared().campaign().levelIds());
    _codex = {};
    loadTower({});
    DebugPlayerData defaults;
    defaults.upgradeLevels.resize(_upgrades.size());
    for (size_t i = 0; i < _upgrades.size(); ++i) defaults.upgradeLevels[i] = _upgrades[i].initialLevel;
    _experience = ExperienceModel(0, _experienceRules);
    _researchLoadout = ResearchSpellLoadout();
    for (size_t i = 0; i < defaults.skillUnlocked.size(); ++i)
    {
        defaults.skillUnlocked[i] = skillDefinition(static_cast<SkillId>(i)).defaultUnlocked;
    }
    debugApplyPlayerData(defaults);
    AXLOGI("[Progression][Sandbox] player data reset to catalog defaults");
}

bool GameData::debugSaveIdle() const
{
    return !_economy.runActive() && !_tower.trip.active() && !_tower.journal.pending() && !_tower.journal.catchingUp();
}

PlayerSaveSnapshot GameData::debugBackup() const
{
    return PlayerSaveStore(platformPlayerSaveStorage()).load(_upgrades, _skills);
}

void GameData::debugRestore(const PlayerSaveSnapshot& snapshot)
{
    PlayerSaveStore(platformPlayerSaveStorage()).save(snapshot, _upgrades, _skills);
    load();
    AXLOGI("[Progression][Sandbox] restored save, stage={}", nextStage());
}

bool GameData::debugSetNextStage(int stage)
{
    if (!debugSaveIdle() || stage < 1 || stage > int(CampaignCatalog::shared().campaign().levels().size())) return false;
    // 只定位战役游标。不发放首通奖励，不改变关卡亲征配置。
    _campaign.setHighestClearedStage(stage - 1);
    _campaign.setHighestRewardedStage(stage - 1);
    save();
    AXLOGI("[Progression][Sandbox] set next stage={}", nextStage());
    return true;
}
#endif

void GameData::startRun()
{
    _economy.startRun();
    AXLOGI("[Campaign][Economy] run started: bankCoins={}, bankCrystals={}", _economy.totalCoins(),
           _economy.totalCrystals());
}

void GameData::abandonRun()
{
    const auto result = _economy.settle(false, 0);
    if (result.committed)
    {
        save();
        AXLOGI("[CampaignCity][Economy] run abandoned: coinsBanked={}, totalCoins={}, crystals={}",
               result.coinsEarned, result.totalCoins, result.totalCrystals);
    }
}

bool GameData::recordKill(int coins)
{
    return _economy.recordKill(coins);
}

void GameData::checkpointRun()
{
    _economy.checkpointRun();
}

void GameData::rewindToCheckpoint()
{
    _economy.rewindToCheckpoint();
}

SettlementSummary GameData::settleRun(bool victory, int stage, int clearCrystalReward, oath::Outcome outcome)
{
    const bool dispatched = _tower.trip.active();
    const int faithBefore = _tower.faith.points;
    const auto before = _tower.report;
    outcome.gross = _economy.runCoins();
    auto result = dispatched ? _economy.discardRun(victory) : _economy.settle(victory, clearCrystalReward);
    if (result.committed)
    {
        const int starsBefore = _campaign.earnedStars(stage);  // 要在 completeStage 记通关之前取
        const bool advanced = victory && _campaign.completeStage(stage, FIRST_CLEAR_LOOT_ENABLED);
        const auto& levels = CampaignCatalog::shared().campaign().levels();
        result.stars = rateRun(victory, stage, starsBefore, outcome);
        result.stageAdvanced = advanced;
        if (dispatched && advanced)
        {
            result.crystalsEarned = _economy.grantCrystals(clearCrystalReward);
            result.totalCrystals = _economy.totalCrystals();
        }
        _tower.settle(_economy, result, stage, outcome, levels,
                      nextStage(), _campaign.state());
        if (!_tower.history.entries().empty())
        {
            const auto& entry = _tower.history.entries().front();
            const auto& stats = entry.stats;
            AXLOGI("[OathTower] battle={} won={} wall={} control={} tier={} priority={} "
                   "player={}/{} machine={}/{} reached={}/{} fastTarget={}/{} "
                   "seals={} blocked={} spell={} order={} tower={} miracle={}",
                   entry.stage, entry.victory, entry.wall, int(entry.control), entry.tier, int(entry.policy),
                   stats.player.hits, stats.player.shots, stats.machine.hits, stats.machine.shots,
                   stats.reached, stats.runners, stats.atRunners, stats.mixedVolleys,
                   stats.seals, stats.blockedArrows,
                   stats.playerSpells, stats.machineSpells, stats.tower, stats.miracle);
        }
        if (dispatched)
        {
            result.coinsEarned = _economy.totalCoins() - result.totalCoins;
            result.totalCoins = _economy.totalCoins();
            AXLOGI("[OathTower] stage={}, victory={}, wins={}, transit={}, delivered={}, lost={}, raided={}, stop={}",
                   stage, victory, _tower.report.wins, _tower.trip.transit, _tower.report.delivered,
                   _tower.report.lost, _tower.report.raided, int(_tower.report.stop));
        }
        result.codex = collectCodex(victory, outcome.seen);
        if (result.codex.reward.any())
        {
            result.totalCoins = _economy.totalCoins();
            result.totalCrystals = _economy.totalCrystals();
        }
        const int xp = _experience.grantBattle(result.kills, victory, attributeValue("experience_bonus"));
        if (dispatched && _tower.journal.catchingUp())
        {
            const auto& r = _tower.report;
            const int raid = r.raided - before.raided;
            _tower.journal.record({0, r.stop, r.stage, int(victory), result.coinsEarned + raid, raid,
                _tower.trip.transit, r.costs - before.costs, r.lost - before.lost,
                result.crystalsEarned, xp, _tower.faith.points - faithBefore});
        }
        save();
        AXLOGI("[OathTower][Progression][Campaign][Economy] run settled: stage={}, current={}, victory={}, advanced={}, kills={}, "
               "coinsEarned={}, crystalsEarned={}", stage, _campaign.state().currentLevelId, victory, advanced, result.kills,
               result.coinsEarned, result.crystalsEarned);
    }
    return result;
}

// 评级随结算一起入账：只看这一局的真实战报，拿到的星并入存档，只增不减。
StarUpdate GameData::rateRun(bool victory, int stage, int starsBefore, const oath::Outcome& outcome)
{
    StarUpdate update;
    const auto& levels = CampaignCatalog::shared().campaign().levels();
    if (!victory || stage < 1 || stage > static_cast<int>(levels.size())) return update;
    const auto plan = RatingConfig::shared().plan(levels[stage - 1].rating);
    RunFacts facts;
    facts.victory = true;
    facts.wall = outcome.wall;
    facts.leaks = outcome.stats.reached;
    if (const auto& boss = outcome.stats.boss)
    {
        facts.hasBoss = true;
        facts.bossDefeated = boss->defeated;
        facts.bossVolleys = boss->volleys;
    }
    const auto stored = _campaign.state().stars.find(levels[stage - 1].id);
    update = ::rateRun(plan, facts, starsBefore, stored == _campaign.state().stars.end() ? 0 : stored->second.bestWall);
    _campaign.recordStars(stage, update.earned, outcome.wall);
    AXLOGI("[Campaign][Stars] stage={}, offered={}, before={}, earned={}, total={}, wall={}, leaks={}", stage,
           update.offered, update.before, update.earned, update.total, outcome.wall, facts.leaks);
    return update;
}

// 图鉴随这一局的结算一起入账：新遇见、新收录和首次收录奖励在同一次存档里提交。
CodexUpdate GameData::collectCodex(bool victory, const std::set<MonsterType>& encountered)
{
    auto update = CollectionModel::settle(_codex, victory, encountered, MonsterCodex::shared());
    update.reward.coins = _economy.grantCoins(update.reward.coins);
    update.reward.crystals = _economy.grantCrystals(update.reward.crystals);
    if (update.changed())
        AXLOGI("[Campaign][Codex] victory={}, newlySeen={}, newlyCollected={}, coins={}, crystals={}", victory,
               update.newlySeen.size(), update.newlyCollected.size(), update.reward.coins, update.reward.crystals);
    return update;
}

SettlementSummary GameData::settleEndlessRun()
{
    auto result = _economy.settle(false, 0);
    if (result.committed)
    {
        _experience.grantBattle(result.kills, false, attributeValue("experience_bonus"));
        save();
        AXLOGI("[Progression][Endless][Economy] run settled: kills={}, coinsEarned={}", result.kills,
               result.coinsEarned);
    }
    return result;
}

SettlementSummary GameData::settlePracticeRun(bool victory)
{
    auto result = _economy.discardRun(victory);
    if (result.committed)
    {
        AXLOGI("[DevelopmentMenu][Core] practice run discarded: victory={}, kills={}, bankCoins={}, "
               "bankCrystals={}", victory, result.kills, result.totalCoins, result.totalCrystals);
    }
    return result;
}

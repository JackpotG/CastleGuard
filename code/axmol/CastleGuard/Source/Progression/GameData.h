#pragma once

#include "Campaign/CampaignProgressionModel.h"
#include "Oath/OathProgress.h"
#include "Campaign/CampaignReward.h"
#include "Campaign/CollectionModel.h"
#include "Battle/CombatDamage.h"
#include "Battle/CastleDefenseModel.h"
#include "Progression/ExperienceModel.h"
#include "Progression/EconomyModel.h"
#include "Progression/ProgressionModel.h"
#include "Progression/ProgressionTypes.h"

#include <array>
#include <string>
#include <vector>

#ifndef CG_DEBUG_TOOLS
#define CG_DEBUG_TOOLS 1
#endif

struct CampaignBattleSupplies
{
    bool wallKit = false;
    bool manaCharm = false;
};

#if CG_DEBUG_TOOLS
struct PlayerSaveSnapshot;
struct DebugPlayerData
{
    int coins = 0;
    int crystals = 0;
    int highestClearedStage = 0;
    int highestRewardedStage = 0;
    int wallKitStock = 0;
    int manaCharmStock = 0;
    std::vector<int> upgradeLevels;
    std::array<bool, static_cast<size_t>(SkillId::Count)> skillUnlocked{};
};
#endif

// 跨平台玩家数据入口。钱包、升级与技能解锁统一持久化；局内临时状态仍由场景管理。
class GameData
{
public:
    static GameData& getInstance();

    GameData(const GameData&)            = delete;
    GameData& operator=(const GameData&) = delete;

    void startRun();
    void abandonRun();
    bool recordKill(int coins = EconomyModel::COINS_PER_KILL);
    void checkpointRun();
    void rewindToCheckpoint();
    SettlementSummary settleRun(bool victory, int stage, int clearCrystalReward, oath::Outcome outcome = {});
    const oath::Progress& tower() const { return _tower; }
    bool towerAction(oath::Action action, int index = 0);
    bool dispatch(oath::Order order, int64_t now, int repeatStage = 0);
    int recall(oath::Stop reason);
    int recallCargo();
    void delayExpedition(int64_t delay);
    void suspendExpedition(int64_t now);
    void beginOfflineReturn(int64_t now);
    void finishOfflineReturn();
    void acknowledgeOfflineReturn();
    void takeCommand();
    int expeditionStage() const;
    Attendance attendanceAt(int stage) const;
    SettlementSummary settleEndlessRun();
    SettlementSummary settlePracticeRun(bool victory);
    std::vector<SkillId> beginStage(int stage);
    int nextStage() const { return _campaign.nextStage(); }
    bool hasUnclearedStages() const { return _campaign.hasUnclearedStages(); }
    bool hasClearedLevel(const std::string& id) const { return _campaign.state().cleared.count(id) != 0; }
    int highestClearedStage() const { return _campaign.highestClearedStage(); }
    int pendingCampaignRewardStage() const { return _campaign.pendingRewardStage(); }
    CampaignRewardContext campaignRewardContext(int stage) const;
    bool claimCampaignReward(int stage, CampaignRewardId id);
    CampaignBattleSupplies consumeCampaignSupplies();
    int wallKitStock() const { return _wallKitStock; }
    const CodexProgress& codex() const { return _codex; }
    int manaCharmStock() const { return _manaCharmStock; }

    const std::vector<UpgradeDefinition>& upgradeDefinitions() const { return _upgrades; }
    const std::vector<UpgradeAttribute>& upgradeAttributes() const { return _attributes; }
    const UpgradeDefinition& upgradeDefinition(UpgradeId id) const;
    const SkillDefinition& skillDefinition(SkillId id) const;
    int upgradeLevel(UpgradeId id) const;
    bool upgradePrerequisiteMet(UpgradeId id) const;
    bool skillPrerequisiteMet(SkillId id) const;
    bool isSkillUnlocked(SkillId id) const;
    PurchaseResult purchaseUpgrade(UpgradeId id);
    PurchaseResult unlockSkill(SkillId id);

    bool usesResearchTree() const;
    std::vector<ResearchSpellId> learnedResearchSpells() const;
    const UpgradeDefinition* researchSpell(ResearchSpellId id) const;
    SpellLevel researchSpellStats(ResearchSpellId id) const;
    const ResearchSpellLoadout::Slots& researchLoadout() const { return _researchLoadout.slots(); }
    bool equipResearchSpell(ResearchSpellId id, int slot);
    int researchSpellSlot(ResearchSpellId id) const { return _researchLoadout.slotOf(id); }
    CastleDefenseStats castleDefenseStats() const;
    float attributeValue(const std::string& key) const;
    float enemyHealthMultiplier() const { return usesResearchTree() ? _enemyHealthMultiplier : 1; }
    const ExperienceModel& experience() const { return _experience; }

    int arrowDamage() const;
    float fireIntervalMultiplier() const;
    int multiShotCount() const;
    int wallMaxHealth() const;
    int wallArmor() const;
    DamageReflection wallReflection() const;
    CombatAbilities wallAbilities() const;
    float knockbackDistance() const;
    float criticalChance() const;
    float manaRegenBonus() const;
    float spellManaCostMultiplier() const;

#if CG_DEBUG_TOOLS
    DebugPlayerData debugPlayerData() const;
    void debugApplyPlayerData(const DebugPlayerData& data);
    void debugResetPlayerData();
    bool debugSaveIdle() const;
    PlayerSaveSnapshot debugBackup() const;
    void debugRestore(const PlayerSaveSnapshot& snapshot);
    bool debugSetNextStage(int stage);
#endif

    const EconomyModel& economy() const { return _economy; }

private:
    GameData();

    void loadCatalog();
    void load();
    void save() const;
    float upgradeValue(UpgradeId id) const;

    void restoreResearchLoadout();
    void loadTower(const std::string& saved);
    CodexUpdate collectCodex(bool victory, const std::set<MonsterType>& encountered);
    StarUpdate rateRun(bool victory, int stage, int starsBefore, const oath::Outcome& outcome);
    oath::Progress _tower;
    EconomyModel _economy;
    ExperienceRules _experienceRules;
    ExperienceModel _experience;
    ResearchSpellLoadout _researchLoadout;
    float _enemyHealthMultiplier = 1;
    ProgressionModel _progression;
    CampaignProgressionModel _campaign;
    CodexProgress _codex;
    int _wallKitStock = 0;
    int _manaCharmStock = 0;
    std::vector<UpgradeDefinition> _upgrades;
    std::vector<UpgradeAttribute> _attributes;
    std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)> _skills;
};

#pragma once

#include "Battle/CombatAbilities.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

enum class Currency
{
    Coins,
    Crystals,
};

// 节点句柄按目录生成；前九个名字仅保留旧目录与战斗属性的兼容入口。存档始终使用 key。
enum class UpgradeId
{
    None = -1,
    ArrowDamage = 0,
    FireRate,
    MultiShot,
    WallHealth,
    HeavyStrike,
    Precision,
    ManaFlow,
    WallArmor,
    SpellEfficiency,
    Count,
};

enum class UpgradeTrack
{
    Defense,
    Bow,
    Magic,
    None = Defense, // Legacy C++ callers used None for city defense.
};

enum class SkillId
{
    Fireball = 0,
    Freeze,
    ArrowRain,
    Lightning,
    Count,
};

struct UpgradeEffect
{
    std::string attribute;
    std::string operation = "add";
    std::vector<float> values;
};

struct UpgradeAttribute
{
    std::string key;
    std::string name;
    float baseValue = 0;
    float minimum = 0;
    float maximum = 0;
};

struct UpgradeRequirement
{
    UpgradeId id = UpgradeId::None;
    int level = 1;
};

struct UpgradeDefinition
{
    UpgradeId id = UpgradeId::ArrowDamage;
    std::string key;
    std::string name;
    std::string description;
    Currency currency = Currency::Coins;
    std::vector<int> costs;       // costs[level] 是从当前等级升一级的价格
    std::vector<float> values;    // 旧构造接口及首个效果的兼容快照；实际战斗统一读取 effects
    UpgradeId prerequisite = UpgradeId::None;
    int requiredLevel = 0;
    int treeRow = -1;
    float treeX = 0.5f;
    UpgradeTrack track = UpgradeTrack::Defense;

    std::vector<UpgradeEffect> effects;
    int unlockStage = 0;
    std::vector<UpgradeRequirement> prerequisites; // 所有前置同时满足；空时兼容旧单前置字段
    CombatAbilities abilities;  // 声明该节点可授予的能力；参数由 effects 随等级成长。

    int maxLevel() const { return static_cast<int>(costs.size()); }
};

struct SkillDefinition
{
    SkillId id = SkillId::Fireball;
    std::string key;
    std::string name;
    std::string description;
    int unlockCost       = 0;
    bool defaultUnlocked = false;
    int unlockStage      = 0;  // >0 表示进入该关自动解锁；0 表示不由关卡里程碑解锁
    int treeRow          = 0;
    float treeX          = 0.5f;  // 研究树横向位置，0..1
    SkillId prerequisite = SkillId::Count;
    std::vector<SkillId> prerequisites;
};

std::vector<UpgradeRequirement> upgradeRequirements(const UpgradeDefinition& definition);
bool validUpgradeDefinition(const UpgradeDefinition& definition);
std::vector<SkillId> skillRequirements(const SkillDefinition& definition);

bool parseSkillCatalog(const std::string& json, std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)>& skills);
bool validResearchTree(const std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)>& skills);
bool validUpgradeTree(const std::vector<UpgradeDefinition>& upgrades);
bool migrateLegacyUpgradeLayout(std::vector<UpgradeDefinition>& upgrades);
inline bool validUpgradeTree(const std::array<UpgradeDefinition, static_cast<size_t>(UpgradeId::Count)>& upgrades)
{
    return validUpgradeTree(std::vector<UpgradeDefinition>(upgrades.begin(), upgrades.end()));
}
std::vector<UpgradeAttribute> defaultUpgradeAttributes();
bool parseUpgradeCatalog(const std::string& json, std::vector<UpgradeDefinition>& upgrades, std::string* error = nullptr,
                         const std::vector<UpgradeAttribute>& attributes = defaultUpgradeAttributes());
bool parseUpgradeAttributes(const std::string& json, std::vector<UpgradeAttribute>& attributes);
float evaluateUpgradeAttribute(const UpgradeAttribute& attribute, const std::vector<UpgradeDefinition>& upgrades,
                               const class ProgressionModel& progression);
CombatAbilities evaluateUpgradeAbilities(const std::vector<UpgradeAttribute>& attributes,
                                         const std::vector<UpgradeDefinition>& upgrades,
                                         const class ProgressionModel& progression);
int wallDamageAfterArmor(int rawDamage, int armor);

enum class PurchaseStatus
{
    Purchased,
    InsufficientFunds,
    MaxLevel,
    AlreadyUnlocked,
    PrerequisiteLocked,
    InvalidDefinition,
};

struct PurchaseResult
{
    PurchaseStatus status = PurchaseStatus::InvalidDefinition;
    Currency currency     = Currency::Coins;
    int cost              = 0;

    bool purchased() const { return status == PurchaseStatus::Purchased; }
};

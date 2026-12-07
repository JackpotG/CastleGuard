#include "Progression/GameData.h"

#include <algorithm>

int ProgressionModel::upgradeLevel(UpgradeId id) const
{
    const auto index = static_cast<size_t>(id);
    return index < _levels.size() ? _levels[index] : 0;
}

bool ProgressionModel::isSkillUnlocked(SkillId id) const
{
    const auto index = static_cast<size_t>(id);
    return index < _unlocked.size() && _unlocked[index];
}

bool ProgressionModel::meetsUpgradePrerequisite(const UpgradeDefinition& definition, int stage) const
{
    if (stage < definition.unlockStage) return false;
    const auto requirements = upgradeRequirements(definition);
    // Preserve owned multi-shot saves across single-parent format migration; multiple conditions still all apply.
    if (requirements.size() == 1 && definition.key == "multi_shot" && upgradeLevel(definition.id) > 0)
        return true;
    return std::all_of(requirements.begin(), requirements.end(), [&](const auto& requirement) {
        return requirement.id != UpgradeId::None && requirement.level > 0 &&
               upgradeLevel(requirement.id) >= requirement.level;
    });
}

void ProgressionModel::setUpgradeLevel(UpgradeId id, int level)
{
    const auto index = static_cast<size_t>(id);
    if (id == UpgradeId::None || index >= 4096) return;
    if (index >= _levels.size()) _levels.resize(index + 1);
    _levels[index] = std::max(0, level);
}

void ProgressionModel::setSkillUnlocked(SkillId id, bool unlocked)
{
    const auto index = static_cast<size_t>(id);
    if (index < _unlocked.size())
    {
        _unlocked[index] = unlocked;
    }
}

PurchaseResult ProgressionModel::purchaseUpgrade(EconomyModel& economy,
                                                 const UpgradeDefinition& definition, int stage)
{
    PurchaseResult result;
    result.currency = definition.currency;
    if (!validUpgradeDefinition(definition) || static_cast<size_t>(definition.id) >= 4096)
    {
        return result;
    }

    const int level = upgradeLevel(definition.id);
    if (!definition.canUpgrade(level))
    {
        result.status = PurchaseStatus::MaxLevel;
        return result;
    }

    if (!meetsUpgradePrerequisite(definition, stage))
    {
        result.status = PurchaseStatus::PrerequisiteLocked;
        return result;
    }

    result.cost = definition.costAtLevel(level);
    const bool paid = definition.currency == Currency::Coins ? economy.spendCoins(result.cost)
                                                              : economy.spendCrystals(result.cost);
    if (!paid)
    {
        result.status = PurchaseStatus::InsufficientFunds;
        return result;
    }

    setUpgradeLevel(definition.id, level + 1);
    result.status = PurchaseStatus::Purchased;
    return result;
}
bool ProgressionModel::meetsSkillPrerequisites(const SkillDefinition& definition) const
{
    const auto requirements = skillRequirements(definition);
    return std::all_of(requirements.begin(), requirements.end(), [&](SkillId id) { return isSkillUnlocked(id); });
}

PurchaseResult ProgressionModel::unlockSkill(EconomyModel& economy, const SkillDefinition& definition)
{
    PurchaseResult result;
    result.currency = Currency::Crystals;
    result.cost     = definition.unlockCost;
    if (definition.id == SkillId::Count || definition.key.empty() ||
        definition.unlockCost <= 0 || definition.unlockStage > 0)
    {
        return result;
    }
    if (isSkillUnlocked(definition.id))
    {
        result.status = PurchaseStatus::AlreadyUnlocked;
        return result;
    }
    if (!meetsSkillPrerequisites(definition))
    {
        result.status = PurchaseStatus::PrerequisiteLocked;
        return result;
    }
    if (!economy.spendCrystals(definition.unlockCost))
    {
        result.status = PurchaseStatus::InsufficientFunds;
        return result;
    }
    setSkillUnlocked(definition.id, true);
    result.status = PurchaseStatus::Purchased;
    return result;
}

bool ProgressionModel::grantUpgradeLevel(const UpgradeDefinition& definition)
{
    if (!validUpgradeDefinition(definition) || static_cast<size_t>(definition.id) >= 4096)
    {
        return false;
    }
    const int level = upgradeLevel(definition.id);
    if (!definition.canUpgrade(level) || !meetsUpgradePrerequisite(definition))
    {
        return false;
    }
    setUpgradeLevel(definition.id, level + 1);
    return true;
}

std::vector<SkillId> ProgressionModel::unlockSkillsForStage(
    int stage, const std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)>& definitions)
{
    std::vector<SkillId> result;
    for (size_t pass = 0; pass < definitions.size(); ++pass)
    {
        bool changed = false;
        for (const auto& definition : definitions)
        {
            if (definition.unlockStage > 0 && stage >= definition.unlockStage &&
                !isSkillUnlocked(definition.id) &&
                meetsSkillPrerequisites(definition))
            {
                setSkillUnlocked(definition.id, true);
                result.push_back(definition.id);
                changed = true;
            }
        }
        if (!changed) break;
    }
    return result;
}

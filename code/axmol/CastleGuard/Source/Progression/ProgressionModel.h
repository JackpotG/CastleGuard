#pragma once

#include "Progression/EconomyModel.h"
#include "Progression/ProgressionTypes.h"

#include <array>
#include <vector>

// 纯成长规则：只保存等级/解锁状态，价格和效果由外部数值表提供。
class ProgressionModel
{
public:
    int upgradeLevel(UpgradeId id) const;
    bool isSkillUnlocked(SkillId id) const;
    bool meetsUpgradePrerequisite(const UpgradeDefinition& definition, int stage = 1) const;
    void setUpgradeLevel(UpgradeId id, int level);
    void setSkillUnlocked(SkillId id, bool unlocked);

    PurchaseResult purchaseUpgrade(EconomyModel& economy, const UpgradeDefinition& definition, int stage = 1);
    PurchaseResult unlockSkill(EconomyModel& economy, const SkillDefinition& definition);
    bool meetsSkillPrerequisites(const SkillDefinition& definition) const;
    bool grantUpgradeLevel(const UpgradeDefinition& definition);
    std::vector<SkillId> unlockSkillsForStage(
        int stage, const std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)>& definitions);

private:
    std::vector<int> _levels = std::vector<int>(static_cast<size_t>(UpgradeId::Count), 0);
    std::array<bool, static_cast<size_t>(SkillId::Count)> _unlocked{};
};

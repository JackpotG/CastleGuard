#include "Progression/PurchaseCost.h"
#include "Progression/EffectCurve.h"
#include "Progression/ProgressionTypes.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

int UpgradeDefinition::clampLevel(int level) const
{
    return std::clamp(level, 0, maxLevel());
}

bool UpgradeDefinition::canUpgrade(int level) const
{
    return level >= 0 && level < maxLevel();
}

int UpgradeDefinition::costAtLevel(int level) const
{
    if (costs.empty() || !canUpgrade(level)) return 0;
    return purchaseCost(costs, costIncrement, level);
}

float UpgradeDefinition::effectValueAtLevel(const UpgradeEffect& effect, int level) const
{
    if (effect.values.empty()) return 0;
    const int safeLevel = clampLevel(level);
    if (static_cast<size_t>(safeLevel) < effect.values.size()) return effect.values[safeLevel];
    const int steps = safeLevel - static_cast<int>(effect.values.size()) + 1;
    return extendEffect(effect.values.back(),steps,effect.growth.value,
                        effect.growth.type==UpgradeGrowthType::Exponential);
}

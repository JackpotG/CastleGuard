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
    if (level < configuredLevels()) return costs[level];
    const int64_t steps = static_cast<int64_t>(level) - configuredLevels() + 1;
    return static_cast<int>(std::min<int64_t>(std::numeric_limits<int>::max(),
        costs.back() + steps * costIncrement));
}

float UpgradeDefinition::effectValueAtLevel(const UpgradeEffect& effect, int level) const
{
    if (effect.values.empty()) return 0;
    const int safeLevel = clampLevel(level);
    if (static_cast<size_t>(safeLevel) < effect.values.size()) return effect.values[safeLevel];
    const int steps = safeLevel - static_cast<int>(effect.values.size()) + 1;
    const double base = effect.values.back();
    double value = base;
    if (effect.growth.type == UpgradeGrowthType::Linear)
        value += static_cast<double>(steps) * effect.growth.value;
    else if (base != 0)
    {
        // 对数域计算避免大等级幂溢出；0 基数仍保持 0，倍率效果保持正数。
        const double exponent = std::log(std::abs(base)) + steps * std::log(effect.growth.value);
        value = std::copysign(std::exp(std::clamp(exponent,
            std::log(static_cast<double>(std::numeric_limits<float>::min())),
            std::log(static_cast<double>(std::numeric_limits<float>::max())))), base);
    }
    return static_cast<float>(std::clamp(value, -static_cast<double>(std::numeric_limits<float>::max()),
        static_cast<double>(std::numeric_limits<float>::max())));
}

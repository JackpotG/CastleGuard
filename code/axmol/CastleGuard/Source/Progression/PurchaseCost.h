#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>
#include <vector>

// Both facilities index the price by the step being purchased, then extend the last price linearly.
inline int purchaseCost(const std::vector<int>& costs, int increment, int step)
{
    if (step < 0 || costs.empty()) return 0;
    if (step < static_cast<int>(costs.size())) return costs[step];
    const int64_t extra = int64_t(step) - static_cast<int>(costs.size()) + 1;
    return static_cast<int>(std::min<int64_t>(std::numeric_limits<int>::max(), costs.back() + extra * increment));
}

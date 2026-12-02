#pragma once

#include <limits>

inline int addClamped(int value, int amount)
{
    if (amount > 0 && value > std::numeric_limits<int>::max() - amount)
        return std::numeric_limits<int>::max();
    return value + amount;
}

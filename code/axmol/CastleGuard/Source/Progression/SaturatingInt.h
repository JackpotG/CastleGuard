#pragma once

#include <limits>

template <typename T>
inline T addClamped(T value, T amount)
{
    if (amount > 0 && value > std::numeric_limits<T>::max() - amount)
        return std::numeric_limits<T>::max();
    return value + amount;
}

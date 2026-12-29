#pragma once
#include <array>
#include <cstdint>
#include <algorithm>
#include <limits>

namespace oath
{
// The same declarations generate the reader and the workbench schema.
#define OATH_INT(key, lo, hi, value, section, label) int key = value;
#define OATH_FLOAT(key, lo, hi, value, section, label) float key = float(value);
#define OATH_ROW(key, n, lo, hi, section, label, ...) std::array<int, n> key{__VA_ARGS__};
struct MachineTuning
{
#include "Oath/MachineTuning.def"
};
struct OathTuning
{
#include "Oath/OathTuning.def"

    bool crisis(float wall, int maximum) const { return wall <= (crisisPercent / 100.f) * maximum; }
    int markedDamage(int damage) const
    {
        const int64_t bonus = std::max<int64_t>(1, int64_t(damage) * markBonus / 100);
        return int(std::min<int64_t>(std::numeric_limits<int>::max(), damage + bonus));
    }
    int finisherDamage(int damage) const
    {
        return int(std::min<int64_t>(std::numeric_limits<int>::max(), int64_t(damage) * finisherScale));
    }
};
#undef OATH_INT
#undef OATH_FLOAT
#undef OATH_ROW
}

#pragma once
#include "Oath/OathCosts.h"
#include <algorithm>
#include <initializer_list>

namespace oath::layout
{
#define OATH_SLOTS(...) {__VA_ARGS__},
#define OATH_DISTANCE(key, value)
inline constexpr std::initializer_list<int> machineSlots[] = {
#include "UI/OathLayout.def"
};
#undef OATH_DISTANCE
#undef OATH_SLOTS
#define OATH_SLOTS(...)
#define OATH_DISTANCE(key, value) inline constexpr int key = value;
#include "UI/OathLayout.def"
#undef OATH_DISTANCE
#undef OATH_SLOTS

constexpr float columnX(int column) { return (column-1.5f)*columnStep; }
constexpr float machineStep(int rows) { return std::min(float(machineMaxStep),float(machineHeight)/rows); }
constexpr float rowY(bool miracle, int rows, int row)
{
    if (miracle)
        return rows==4 ? denseRootY-row*denseBranchStep : rootY-row*branchStep;
    return machineCenter+((rows-1)*.5f-row)*machineStep(rows);
}
}

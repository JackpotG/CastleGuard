#pragma once

#include "Campaign/LevelModifiers.h"

#include <cstddef>

// 战场规则里需要“决定出什么、出在哪”的纯函数。魔力回复和箭速倍数直接取自 ModifierBalance，
// 由场景应用到 SkillResources 和 PlayerCombatStats，不在这里重复一层。

enum class FlankSide
{
    None,
    Left,
    Right,
};

// 双翼夹击：ordinal 是本关出生线出怪的序号（从 0 起）。每隔 every 只有一只改走侧翼，左右轮流。
FlankSide flankSide(int ordinal, int every);

// 精英增援：第 waveIndex 波的第 slot 个增援精英的词缀。四种词缀按固定顺序轮转，
// 起点随波次错开，所以同一关每波的增援不同，整关的出现次数也均匀。
EliteAffix reinforcementAffix(std::size_t waveIndex, int slot);

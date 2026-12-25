#pragma once

#include "Battle/CombatDamage.h"
#include "Battle/MonsterAttack.h"
#include "axmol.h"

// 近战、自爆和飞行中的敌弹使用同一份攻城事件。即使来源已经离场，也能按原落点和招式表现。
struct WallStrike
{
    ax::Vec2 target;
    int damage = 0;
    MonsterInstanceId source = 0;
    MonsterAction action = MonsterAction::None;
};

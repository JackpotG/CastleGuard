#pragma once

#include "Battle/ModifierBalance.h"

// 精英词缀的纯规则：怪物出生时的数值修饰、再生的回血节奏、号令的范围判定。
// 不依赖 Axmol；场景只负责把结果用到具体怪物上。每只精英最多一个词缀，Boss 不使用词缀。
struct EliteModifiers
{
    float hpScale = 1.0f;
    float bodyScale = 1.0f;
    float speedScale = 1.0f;     // 乘在出生时已确定的移速上
    float intervalScale = 1.0f;  // 乘在行动间隔上
    int coinBonus = 0;           // 额外金币掉落
};

// None 返回全 1 的空修饰；任何词缀都附带金币加成，因为精英更难打。
EliteModifiers eliteModifiers(EliteAffix affix, const ModifierBalance& balance);

// 再生：secondsSinceDamage 在受伤时由调用方清零。返回本帧应回复的生命，已按缺失生命截断。
float regenHeal(float& secondsSinceDamage, float delta, float hp, float maxHp, const RegenParameters& parameters);

// 号令：以像素为单位的相对位移是否落在号令范围内（含边界）。
bool withinCommandRange(float dx, float dy, const CommandParameters& parameters);

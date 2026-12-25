#pragma once

#include <cstdint>

using MonsterInstanceId = uint64_t;

enum class DamageKind { Attack, Magic, Reflected, Lava };

struct DamageReflection
{
    float flat = 0.0f;
    float ratio = 0.0f;  // 0.25 = 实际扣血的 25%
    float incomingRatio = 0.0f;  // 以减伤前的本次伤害为基数
};

struct DamageResult
{
    float remainingHealth = 0.0f;
    float applied = 0.0f;
    int reflected = 0;
};

int damageAfterArmor(int damage, int armor);

// 伤害数值规则的唯一入口；不依赖场景、对象池或 UI。
DamageResult resolveCombatDamage(float health, int damage, int armor, DamageReflection reflection,
                                 DamageKind kind = DamageKind::Attack, bool blocked = false);

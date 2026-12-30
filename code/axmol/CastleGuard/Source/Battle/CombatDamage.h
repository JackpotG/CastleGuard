#pragma once

#include <cstdint>

using MonsterInstanceId = uint64_t;

enum class GameMode;
enum class MonsterType;

enum class DamageKind { Attack, Magic, Reflected, Lava };

// 出手时确定来源。换手后，已离弦的箭与已施放的法术仍归原来的操作者。
enum class CombatSource { Player, Machine, Tower, Miracle };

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

// 旧版闪电直击与闯关首领受到的旧火球、箭雨单次命中共用此值。研究树法术仍读逐级配表。
inline constexpr int LEGACY_SPELL_DIRECT_DAMAGE = 99;
int legacyAreaSpellDamage(float health, GameMode mode, MonsterType type);

// 伤害数值规则的唯一入口；不依赖场景、对象池或 UI。
DamageResult resolveCombatDamage(float health, int damage, int armor, DamageReflection reflection,
                                 DamageKind kind = DamageKind::Attack, bool blocked = false);

#include "Battle/CombatDamage.h"
#include "Battle/BattleModeProfile.h"
#include "Campaign/CampaignConfig.h"

#include <algorithm>
#include <cmath>
#include <limits>

int damageAfterArmor(int damage, int armor)
{
    return damage > 0 ? std::max(1, damage - std::max(0, armor)) : 0;
}

int legacyAreaSpellDamage(float health, GameMode mode, MonsterType type)
{
    if (!std::isfinite(health) || health <= 0) return 0;
    if (mode == GameMode::Campaign && isBossMonster(type)) return LEGACY_SPELL_DIRECT_DAMAGE;
    return static_cast<int>(std::min<double>(std::ceil(health), std::numeric_limits<int>::max()));
}

DamageResult resolveCombatDamage(float health, int damage, int armor, DamageReflection reflection,
                                 DamageKind kind, bool blocked)
{
    DamageResult result;
    result.remainingHealth = std::isfinite(health) ? std::max(0.0f, health) : 0.0f;
    if (blocked || damage <= 0 || result.remainingHealth <= 0.0f) return result;

    // 魔法和反伤绕过物理护甲。反伤仍只结算一次。
    const int reduced = kind == DamageKind::Attack ? damageAfterArmor(damage, armor) : damage;
    result.applied = std::min(result.remainingHealth, static_cast<float>(reduced));
    result.remainingHealth -= result.applied;
    if (kind == DamageKind::Reflected) return result;

    const double flat = std::isfinite(reflection.flat) ? std::max(0.0f, reflection.flat) : 0.0f;
    const double ratio = std::isfinite(reflection.ratio) ? std::max(0.0f, reflection.ratio) : 0.0f;
    const double incomingRatio = std::isfinite(reflection.incomingRatio) ? std::max(0.0f, reflection.incomingRatio) : 0.0f;
    // 实际扣血项不计过量伤害；减伤前伤害项保留本次攻击的完整数值。
    double amount = std::min(99999.0, flat + result.applied * ratio + damage * incomingRatio);
    // 消除 float 配表带来的整数边界噪声，例如 10 × 0.1 不应向上取整为 2。
    const double nearest = std::round(amount);
    if (nearest > 0 && std::abs(amount - nearest) <= 2 * std::numeric_limits<float>::epsilon() * std::max(1.0, amount))
        amount = nearest;
    result.reflected = static_cast<int>(std::ceil(amount));
    return result;
}

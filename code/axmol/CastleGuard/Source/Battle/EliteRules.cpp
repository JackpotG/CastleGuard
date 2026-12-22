#include "Battle/EliteRules.h"

#include <algorithm>

EliteModifiers eliteModifiers(EliteAffix affix, const ModifierBalance& balance)
{
    EliteModifiers result;
    switch (affix)
    {
    case EliteAffix::Giant:
        result.hpScale = balance.giant().hpScale;
        result.bodyScale = balance.giant().bodyScale;
        result.speedScale = balance.giant().speedScale;
        break;
    case EliteAffix::Swift:
        result.speedScale = balance.swift().speedScale;
        result.intervalScale = balance.swift().intervalScale;
        break;
    case EliteAffix::Regen:
    case EliteAffix::Command:
        break;
    default:
        return result;
    }
    result.coinBonus = balance.eliteCoinBonus();
    return result;
}

float regenHeal(float& secondsSinceDamage, float delta, float hp, float maxHp, const RegenParameters& parameters)
{
    secondsSinceDamage += std::max(0.0f, delta);
    if (secondsSinceDamage < parameters.idleSeconds || hp >= maxHp || maxHp <= 0.0f) return 0.0f;
    return std::min(maxHp - hp, parameters.healPerSecond * maxHp * std::max(0.0f, delta));
}

bool withinCommandRange(float dx, float dy, const CommandParameters& parameters)
{
    return dx * dx + dy * dy <= parameters.radius * parameters.radius;
}

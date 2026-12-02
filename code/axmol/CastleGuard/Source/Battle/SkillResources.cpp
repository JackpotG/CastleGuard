#include "Battle/SkillResources.h"

#include <algorithm>

namespace
{
constexpr std::array<float, SkillResources::COUNT> COOLDOWNS{8.0f, 10.0f, 15.0f, 12.0f};
constexpr std::array<float, SkillResources::COUNT> MANA_COSTS{30.0f, 25.0f, 40.0f, 35.0f};
float s_regenPerSecond = 6.0f;
}

float& SkillResources::regenPerSecond()
{
    return s_regenPerSecond;
}

void SkillResources::reset(float campaignRegenBonus)
{
    _mana = MAX_MANA;
    _campaignRegenBonus = campaignRegenBonus;
    _remaining.fill(0.0f);
}

void SkillResources::fillMana()
{
    _mana = MAX_MANA;
}

void SkillResources::advance(float delta, float permanentRegenBonus, bool infiniteMana, bool noCooldown)
{
    _mana = infiniteMana ? MAX_MANA
                         : std::min(MAX_MANA, _mana +
                             (s_regenPerSecond + _campaignRegenBonus + permanentRegenBonus) * delta);
    for (float& remaining : _remaining)
        remaining = noCooldown ? 0.0f : std::max(0.0f, remaining - delta);
}

SkillResources::Availability SkillResources::availability(int index, float costMultiplier) const
{
    if (index < 0 || index >= COUNT)
        return Availability::CoolingDown;
    if (_remaining[index] > 0.0f)
        return Availability::CoolingDown;
    if (_mana < MANA_COSTS[index] * costMultiplier)
        return Availability::NotEnoughMana;
    return Availability::Ready;
}

bool SkillResources::spend(int index, float costMultiplier)
{
    if (availability(index, costMultiplier) != Availability::Ready)
        return false;
    _mana -= MANA_COSTS[index] * costMultiplier;
    _remaining[index] = COOLDOWNS[index];
    return true;
}

float SkillResources::cooldownDuration(int index) const
{
    return COOLDOWNS[index];
}

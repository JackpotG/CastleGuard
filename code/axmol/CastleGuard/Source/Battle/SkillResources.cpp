#include "Battle/SkillResources.h"

#include <algorithm>
#include <cmath>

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

void SkillResources::configure(float maximumMana, const std::array<float, COUNT>& costs, const std::array<float, COUNT>& cooldowns)
{
    _maximumMana = std::isfinite(maximumMana) ? std::clamp(maximumMana, 1.0f, 99999.0f) : MAX_MANA;
    for (int i = 0; i < COUNT; ++i)
    {
        _costs[i] = std::isfinite(costs[i]) ? std::clamp(costs[i], 0.0f, 99999.0f) : 0;
        _durations[i] = std::isfinite(cooldowns[i]) ? std::clamp(cooldowns[i], .1f, 99999.0f) : 1;
    }
}
void SkillResources::configureLegacy() { configure(MAX_MANA, MANA_COSTS, COOLDOWNS); }
void SkillResources::reset(float campaignRegenBonus)
{
    _mana = _maximumMana;
    _campaignRegenBonus = campaignRegenBonus;
    _remaining.fill(0.0f);
}

void SkillResources::fillMana()
{
    _mana = _maximumMana;
}

void SkillResources::advance(float delta, float permanentRegenBonus, bool infiniteMana, bool noCooldown)
{
    _mana = infiniteMana ? _maximumMana
                         : std::min(_maximumMana, _mana +
                             (s_regenPerSecond + _campaignRegenBonus + permanentRegenBonus) * _regenScale * delta);
    for (float& remaining : _remaining)
        remaining = noCooldown ? 0.0f : std::max(0.0f, remaining - delta);
}

SkillResources::Availability SkillResources::availability(int index, float costMultiplier) const
{
    if (index < 0 || index >= COUNT)
        return Availability::CoolingDown;
    if (_remaining[index] > 0.0f)
        return Availability::CoolingDown;
    if (_mana < _costs[index] * costMultiplier)
        return Availability::NotEnoughMana;
    return Availability::Ready;
}

bool SkillResources::spend(int index, float costMultiplier)
{
    if (availability(index, costMultiplier) != Availability::Ready)
        return false;
    _mana -= _costs[index] * costMultiplier;
    _remaining[index] = _durations[index];
    return true;
}

float SkillResources::cooldownDuration(int index) const
{
    return _durations[index];
}

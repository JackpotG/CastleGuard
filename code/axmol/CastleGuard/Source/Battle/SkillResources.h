#pragma once

#include <array>

// Mana and cooldown rules for the four equipped combat skills.
class SkillResources
{
public:
    static constexpr int COUNT = 4;
    static constexpr float MAX_MANA = 100.0f;

    enum class Availability
    {
        Ready,
        CoolingDown,
        NotEnoughMana,
    };

    void reset(float campaignRegenBonus);
    void fillMana();
    void advance(float delta, float permanentRegenBonus, bool infiniteMana, bool noCooldown);
    Availability availability(int index, float costMultiplier) const;
    bool spend(int index, float costMultiplier);

    float mana() const { return _mana; }
    float manaFraction() const { return _mana / MAX_MANA; }
    float cooldownRemaining(int index) const { return _remaining[index]; }
    float cooldownDuration(int index) const;
    static float& regenPerSecond();

private:
    float _mana = MAX_MANA;
    float _campaignRegenBonus = 0.0f;
    std::array<float, COUNT> _remaining{};
};

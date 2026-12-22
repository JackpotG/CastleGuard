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

    void configure(float maximumMana, const std::array<float, COUNT>& costs, const std::array<float, COUNT>& cooldowns);
    void configureLegacy();
    float maximumMana() const { return _maximumMana; }
    void reset(float campaignRegenBonus);
    // 战场规则“魔力涌动”：整体回复速度的倍数，每局开始时由场景设置，reset 不改它。
    void setRegenScale(float scale) { _regenScale = scale > 0.0f ? scale : 1.0f; }
    void fillMana();
    void advance(float delta, float permanentRegenBonus, bool infiniteMana, bool noCooldown);
    Availability availability(int index, float costMultiplier) const;
    bool spend(int index, float costMultiplier);

    float mana() const { return _mana; }
    float manaFraction() const { return _mana / _maximumMana; }
    float cooldownRemaining(int index) const { return _remaining[index]; }
    float cooldownDuration(int index) const;
    static float& regenPerSecond();

private:
    float _maximumMana = MAX_MANA;
    std::array<float, COUNT> _costs{30, 25, 40, 35};
    std::array<float, COUNT> _durations{8, 10, 15, 12};
    float _mana = MAX_MANA;
    float _campaignRegenBonus = 0.0f;
    float _regenScale = 1.0f;
    std::array<float, COUNT> _remaining{};
};

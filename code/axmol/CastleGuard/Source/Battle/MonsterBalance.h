#pragma once

#include "Campaign/CampaignConfig.h"
#include "Battle/CombatAbilities.h"

#include <array>
#include <cstddef>

struct MonsterParameters
{
    float maxHp              = 1.0f;
    float speedMultiplier    = 1.0f;
    float bodyScale          = 1.0f;
    int actionPower          = 5;
    float actionInterval     = 1.0f;
    float stopRatioMin       = 0.0f;
    float stopRatioMax       = 0.0f;
    float knockbackFactor    = 1.0f;
    int coinDrop             = 1;
    int guardHits            = 0;  // 持盾兵的木盾可格挡几次物理命中
    CombatAbilities abilities;
    std::optional<float> campaignMaxHp;
    std::optional<float> attackRange;  // 从脚底到攻城目标的最大距离，0 表示贴墙。旧表沿用驻足线。
};

// 驻足位置是首选站位，攻击距离是硬上限。推进、击退和射箭预判共用同一停止点。
struct MonsterReach
{
    float limit = 0;
    float stop = 0;

    static MonsterReach resolve(const MonsterParameters& params, float fieldDepth, float random01, bool airborne);
    float travel(float distance) const;
    bool permits(float distance) const;
};

// 游戏从 monsters.json 加载默认值；开发者工具只修改当前进程，重置恢复配表值。
class MonsterBalance
{
public:
    static constexpr size_t TYPE_COUNT = static_cast<size_t>(MonsterType::Count);

    bool loadFromJson(const std::string& json, std::string* error = nullptr);

    float baseSpeed() const { return _baseSpeed; }
    void setBaseSpeed(float value);
    float baseBodyRadius() const { return _baseBodyRadius; }
    void setBaseBodyRadius(float value);

    const MonsterParameters& parameters(MonsterType type) const;
    void setParameters(MonsterType type, const MonsterParameters& value);
    MonsterParameters parametersForLevel(MonsterType type, const LevelConfig* level, float researchScale = 1.0f) const;
    float spawnSpeed(const MonsterParameters& parameters, float random01, float configuredSpeed = 0.0f) const;
    float spawnSpeed(MonsterType type, float random01, float configuredSpeed = 0.0f) const;
    float resolveKnockbackDistance(MonsterType type, float sourceDistance) const;

    void reset(MonsterType type);
    void resetAll();

    float defaultBaseSpeed() const { return _defaultBaseSpeed; }
    float defaultBaseBodyRadius() const { return _defaultBaseBodyRadius; }
    const MonsterParameters& defaultParameters(MonsterType type) const;

private:
    static size_t indexOf(MonsterType type);
    static MonsterParameters sanitize(const MonsterParameters& value);

    float _baseSpeed = 0.0f;
    float _baseBodyRadius = 0.0f;
    std::array<MonsterParameters, TYPE_COUNT> _parameters{};
    float _defaultBaseSpeed = 0.0f;
    float _defaultBaseBodyRadius = 0.0f;
    std::array<MonsterParameters, TYPE_COUNT> _defaultParameters{};
};

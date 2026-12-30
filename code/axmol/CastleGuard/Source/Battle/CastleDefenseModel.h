#pragma once

#include "Battle/CombatDamage.h"
#include "Battle/ResearchSpell.h"

#include <array>
#include <optional>
#include <unordered_map>
#include <vector>

struct CastleDefenseStats
{
    int towers = 0;
    float towerDamage = 40, towerInterval = 1.5f, boltSpeed = 360;
    float retargetWidth = 44;
    float lavaWidth = 0, lavaDamage = 20, lavaSlow = 0;
};
struct DefenseTarget
{
    MonsterInstanceId id = 0;
    SpellPoint position;
    float distanceToWall = 0;
    bool grounded = true;
    int priority = 0;
};
struct DefenseHit
{
    MonsterInstanceId id;
    int damage;
    DamageKind kind = DamageKind::Attack;
};

struct MagicBolt
{
    SpellPoint position;
    MonsterInstanceId target;
    SpellPoint direction;
    SpellPoint launchDirection;
    float remainingDistance;
};

// Owns tower cadence, homing bolts, and each target's fractional lava damage.
class CastleDefenseModel
{
public:
    void reset(CastleDefenseStats stats, SpellPoint leftTower, SpellPoint rightTower);
    void clearProjectiles() { _bolts.clear(); _lavaRemainders.clear(); }
    void setTowerOrigins(SpellPoint left, SpellPoint right) { _towers[0] = left; _towers[1] = right; }
    std::vector<DefenseHit> advance(float delta, const std::vector<DefenseTarget>& targets, int busyTowers = 0);
    float movementMultiplier(const DefenseTarget& target) const;
    // 只在真实发射后的装填期提供经过时间。未开火、空闲、未安装均无值。
    std::optional<float> towerShotAge(int tower) const;
    const CastleDefenseStats& stats() const { return _stats; }
    const std::vector<MagicBolt>& bolts() const { return _bolts; }
private:
    CastleDefenseStats _stats;
    SpellPoint _towers[2];
    std::array<float, 2> _cooldowns{};
    std::vector<MagicBolt> _bolts;
    std::unordered_map<MonsterInstanceId, float> _lavaRemainders;
};

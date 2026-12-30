#pragma once

#include "Battle/CombatDamage.h"
#include <cstddef>
#include <optional>

namespace oath
{
// 以本场第一位首领为对照对象。一次齐射只计一轮，一次施法可以造成多段直接命中。
struct BossRecord
{
    int durationMs = 0, firstVolleyMs = -1;
    int volleys = 0, spellHits = 0;
    bool defeated = false, lethalSpellAtFullHealth = false;

    bool valid() const;
};

class BossEncounter
{
public:
    void restartWave(size_t wave);
    void spawn(MonsterInstanceId id, size_t wave);
    void advance(float seconds);
    void volley(MonsterInstanceId id);
    void hit(MonsterInstanceId id, const DamageResult& damage, bool spell, bool fromFullHealth);
    std::optional<BossRecord> snapshot() const;

private:
    MonsterInstanceId _id = 0;
    size_t _wave = 0;
    double _elapsedMs = 0;
    BossRecord _record;
};
}

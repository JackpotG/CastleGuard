#include "Oath/BossEncounter.h"
#include "Progression/SaturatingInt.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace oath
{
bool BossRecord::valid() const
{
    if (durationMs < 0 || spellHits < 0 || volleys < 0) return false;
    if (volleys ? firstVolleyMs < 0 || firstVolleyMs > durationMs : firstVolleyMs != -1) return false;
    return !lethalSpellAtFullHealth || (defeated && spellHits > 0);
}

void BossEncounter::restartWave(size_t wave)
{
    // 战场重建会回滚当前波，已结算的前一波仍属于这场战斗。
    if (_id && wave <= _wave) *this = {};
}

void BossEncounter::spawn(MonsterInstanceId id, size_t wave)
{
    if (_id || !id) return;
    _id = id;
    _wave = wave;
}

void BossEncounter::advance(float seconds)
{
    if (!_id || _record.defeated || !std::isfinite(seconds) || seconds <= 0) return;
    _elapsedMs = std::min<double>(_elapsedMs + seconds * 1000.0, std::numeric_limits<int>::max());
    _record.durationMs = static_cast<int>(std::round(_elapsedMs));
}

void BossEncounter::volley(MonsterInstanceId id)
{
    if (!_id || _id != id || _record.defeated) return;
    if (!_record.volleys) _record.firstVolleyMs = _record.durationMs;
    _record.volleys = addClamped(_record.volleys, 1);
}

void BossEncounter::hit(MonsterInstanceId id, const DamageResult& damage, bool spell, bool fromFullHealth)
{
    if (!_id || _id != id || _record.defeated || damage.applied <= 0) return;
    if (spell) _record.spellHits = addClamped(_record.spellHits, 1);
    _record.defeated = damage.remainingHealth <= 0;
    _record.lethalSpellAtFullHealth = _record.defeated && spell && fromFullHealth;
}

std::optional<BossRecord> BossEncounter::snapshot() const
{
    if (!_id) return std::nullopt;
    return _record;
}
}

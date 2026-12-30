#include "Battle/MonsterGuard.h"
#include <algorithm>

void MonsterGuard::reset(MonsterType type, int guardHits)
{
    _kind = kindOf(type);
    _initial = _remaining = _kind == Kind::Wood ? std::max(1, guardHits) : (_kind == Kind::Charm ? 1 : 0);
}

namespace
{
SealEvent brokenBy(CombatSource source)
{
    switch (source)
    {
    case CombatSource::Player: return SealEvent::PlayerSpell;
    case CombatSource::Machine: return SealEvent::MachineSpell;
    case CombatSource::Tower: return SealEvent::Tower;
    case CombatSource::Miracle: return SealEvent::Miracle;
    }
    return SealEvent::None;
}
}

MonsterGuard::Impact MonsterGuard::intercept(DamageKind damage, bool dispel, CombatSource source)
{
    const auto before = _kind;
    switch (before)
    {
    case Kind::None: return {};
    case Kind::Seal:
        // 物理来袭没有次数上限。伤害法术或带驱散的神迹解除魔封，本次同时伤及本体。
        if (damage != DamageKind::Magic && !dispel)
            return {before, true, false, damage == DamageKind::Attack ? SealEvent::BlockedArrow : SealEvent::None};
        _kind = Kind::None;
        // 裁决印记令箭矢破封，箭的命中仍归出箭者。
        return {before, false, true, dispel ? SealEvent::Miracle : brokenBy(source)};
    case Kind::Wood:
        if (damage != DamageKind::Attack) return {};  // 举盾只抵挡普通射击，持续灼伤不会一瞬耗光次数。
        if (--_remaining > 0) return {before, true, false};
        break;
    case Kind::Charm: _remaining = 0; break;
    }
    _kind = Kind::None;
    return {before, true, true};
}

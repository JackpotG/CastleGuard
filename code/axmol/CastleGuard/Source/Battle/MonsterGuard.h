#pragma once

#include "Battle/CombatDamage.h"
#include "Campaign/CampaignConfig.h"

// 同一条战斗事件同时交给战报和战场提示。反伤、熔岩与其他盾牌不会计为挡箭。
enum class SealEvent { None, BlockedArrow, PlayerSpell, MachineSpell, Tower, Miracle };

// 防御状态属于本次出生的个体。破盾不换怪、不重置生命或精英词缀。
class MonsterGuard
{
public:
    enum class Kind { None, Wood, Seal, Charm };
    struct Impact
    {
        Kind kind = Kind::None;
        bool blocked = false;
        bool broken = false;
        SealEvent seal = SealEvent::None;
    };

    static constexpr Kind kindOf(MonsterType type)
    {
        switch (type)
        {
        case MonsterType::Buckler: return Kind::Wood;
        case MonsterType::Shield: return Kind::Seal;
        case MonsterType::Aegis: return Kind::Charm;
        default: return Kind::None;
        }
    }

    void reset(MonsterType type, int guardHits);
    Impact intercept(DamageKind damage, bool dispel, CombatSource source = CombatSource::Player);
    bool active() const { return _kind != Kind::None; }
    bool needsMagic() const { return _kind == Kind::Seal; }
    int remaining() const { return _remaining; }
    bool cracked() const { return _kind == Kind::Wood && _remaining < _initial; }

private:
    Kind _kind = Kind::None;
    int _initial = 0;
    int _remaining = 0;
};

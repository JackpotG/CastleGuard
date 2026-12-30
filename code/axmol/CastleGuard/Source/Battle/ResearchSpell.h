#pragma once

#include "Battle/CombatDamage.h"
#include "rapidjson/document.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

// Stable save identities. Research levels belong to the upgrade node, not the loadout.
enum class ResearchSpellId { None = -1, Fireball, GlacialSpike, LightningStrike, Meteor,
    FrostNova, ThunderStorm, Armageddon, IceAge, Ragnarok, Count };
enum class SpellElement { Fire, Ice, Lightning };

struct SpellLevel
{
    float damage = 0;
    float mana = 0;
    float radius = 0;
    float cooldown = 0;
    float duration = 0;
    float secondaryDamage = 0;
    int pulses = 1;
    float pulseInterval = .4f;
    float castDelay = 0;
};

struct ResearchSpellDefinition
{
    ResearchSpellId id = ResearchSpellId::None;
    std::vector<SpellLevel> levels; // Includes the unlearned level zero.
    bool present() const { return id != ResearchSpellId::None; }
    const SpellLevel& at(int level) const;
};

const char* researchSpellKey(ResearchSpellId id);
ResearchSpellId researchSpellId(const std::string& key);
SpellElement researchSpellElement(ResearchSpellId id);
int researchSpellTier(ResearchSpellId id);
bool validResearchSpell(const ResearchSpellDefinition& spell, int levelCount);
bool parseResearchSpell(const rapidjson::Value& json, ResearchSpellDefinition& spell);

class ResearchSpellLoadout
{
public:
    static constexpr int COUNT = 3;
    using Slots = std::array<ResearchSpellId, COUNT>;
    ResearchSpellLoadout() { _slots.fill(ResearchSpellId::None); }
    const Slots& slots() const { return _slots; }
    void restore(Slots slots, const std::vector<ResearchSpellId>& learned);
    bool equip(ResearchSpellId id, int slot, const std::vector<ResearchSpellId>& learned);
    int slotOf(ResearchSpellId id) const;
private:
    Slots _slots;
};

struct SpellPoint { float x = 0, y = 0; };
struct SpellBurst
{
    ResearchSpellId id;
    SpellLevel stats;
    SpellPoint position;
    CombatSource source = CombatSource::Player;
    int pulse = 0; // 从零起计。已触发的每段都带上自己的序号。
    uint32_t castId = 0; // 同一次施放的所有段共用编号，重复选中同一点也能区分。

    bool covers(SpellPoint center) const;
    int directDamage() const;
};

// Owns delayed fire impacts and repeated storm pulses. Presentation cannot deal damage.
class ResearchSpellCasts
{
public:
    struct Cast { SpellBurst burst; float remaining; };
    const std::vector<Cast>& pending() const { return _casts; }
    uint32_t nextCastId() const { return _nextId; }
    void clear() { _casts.clear(); }
    bool schedule(ResearchSpellId id, const SpellLevel& stats, SpellPoint position,
                  CombatSource source = CombatSource::Player);
    std::vector<SpellBurst> advance(float delta);
private:
    std::vector<Cast> _casts;
    uint32_t _nextId = 1;
};

// Per-enemy research effects, reset together when a monster-pool slot is reused.
class ResearchEnemyStatus
{
public:
    void reset() { *this = {}; }
    void poison(float reduction, float duration);
    void freeze(float duration);
    void lightning(float duration);
    void burn(float damagePerSecond, float duration);
    int advance(float delta);
    float movementMultiplier() const;
    float attackMultiplier() const;
    bool frozen() const { return _freeze > 0; }
    bool burning() const { return _burn > 0; }
    bool poisoned() const { return _poison > 0; }
    bool shocked() const { return _lightning > 0; }
private:
    float _poison = 0, _poisonReduction = 0, _freeze = 0, _lightning = 0;
    float _burn = 0, _burnDamage = 0, _damageRemainder = 0;
};

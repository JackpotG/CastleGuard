#include "Battle/ResearchSpell.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>

namespace
{
constexpr std::array<const char*, 9> KEYS{"fireball", "glacial_spike", "lightning_strike", "meteor",
    "frost_nova", "thunder_storm", "armageddon", "ice_age", "ragnarok"};
bool learnedSpell(ResearchSpellId id, const std::vector<ResearchSpellId>& learned)
{
    return id >= ResearchSpellId::Fireball && id < ResearchSpellId::Count &&
        std::find(learned.begin(), learned.end(), id) != learned.end();
}
}

const char* researchSpellKey(ResearchSpellId id)
{
    const int index = static_cast<int>(id);
    return index >= 0 && index < static_cast<int>(KEYS.size()) ? KEYS[index] : "";
}
ResearchSpellId researchSpellId(const std::string& key)
{
    for (size_t i = 0; i < KEYS.size(); ++i)
        if (key == KEYS[i]) return static_cast<ResearchSpellId>(i);
    return ResearchSpellId::None;
}
SpellElement researchSpellElement(ResearchSpellId id)
{
    return static_cast<SpellElement>(std::max(0, static_cast<int>(id)) % 3);
}
int researchSpellTier(ResearchSpellId id) { return 1 + std::max(0, static_cast<int>(id)) / 3; }

const SpellLevel& ResearchSpellDefinition::at(int level) const
{
    static const SpellLevel empty;
    return levels.empty() ? empty : levels[std::clamp(level, 0, static_cast<int>(levels.size()) - 1)];
}

bool validResearchSpell(const ResearchSpellDefinition& spell, int levelCount)
{
    if (!spell.present()) return spell.levels.empty();
    if (spell.id < ResearchSpellId::Fireball || spell.id >= ResearchSpellId::Count ||
        levelCount < 1 || spell.levels.size() != static_cast<size_t>(levelCount + 1)) return false;
    for (size_t i = 0; i < spell.levels.size(); ++i)
    {
        const auto& s = spell.levels[i];
        for (float v : {s.damage, s.mana, s.radius, s.cooldown, s.duration, s.secondaryDamage,
                        s.pulseInterval, s.castDelay})
            if (!std::isfinite(v) || v < 0 || v > 99999) return false;
        if (s.pulses < 1 || s.pulses > 16 || s.pulseInterval < .05f || s.castDelay > 10) return false;
        if (i > 0 && (s.damage <= 0 || s.mana <= 0 || s.radius <= 0 || s.cooldown < .1f)) return false;
        if (i == 0 && (s.damage != 0 || s.secondaryDamage != 0)) return false;
    }
    return true;
}

bool parseResearchSpell(const rapidjson::Value& json, ResearchSpellDefinition& spell)
{
    if (!json.IsObject() || !json.HasMember("id") || !json["id"].IsString() ||
        !json.HasMember("levels") || !json["levels"].IsArray()) return false;
    ResearchSpellDefinition parsed;
    parsed.id = researchSpellId(json["id"].GetString());
    if (!parsed.present()) return false;
    for (const auto& item : json["levels"].GetArray())
    {
        if (!item.IsObject()) return false;
        SpellLevel level;
        const std::pair<const char*, float*> fields[] = {{"damage", &level.damage}, {"mana", &level.mana},
            {"radius", &level.radius}, {"cooldown", &level.cooldown}, {"duration", &level.duration},
            {"secondaryDamage", &level.secondaryDamage}, {"pulseInterval", &level.pulseInterval},
            {"castDelay", &level.castDelay}};
        for (const auto& [key, target] : fields)
        {
            if (!item.HasMember(key) || !item[key].IsNumber()) return false;
            *target = item[key].GetFloat();
        }
        if (!item.HasMember("pulses") || !item["pulses"].IsInt()) return false;
        level.pulses = item["pulses"].GetInt();
        parsed.levels.push_back(level);
    }
    if (!validResearchSpell(parsed, static_cast<int>(parsed.levels.size()) - 1)) return false;
    spell = std::move(parsed);
    return true;
}

void ResearchSpellLoadout::restore(Slots slots, const std::vector<ResearchSpellId>& learned)
{
    _slots.fill(ResearchSpellId::None);
    for (int i = 0; i < COUNT; ++i)
        if (learnedSpell(slots[i], learned) && slotOf(slots[i]) < 0) _slots[i] = slots[i];
    for (auto id : learned)
        if (slotOf(id) < 0)
            for (auto& slot : _slots)
                if (slot == ResearchSpellId::None) { slot = id; break; }
}
bool ResearchSpellLoadout::equip(ResearchSpellId id, int slot, const std::vector<ResearchSpellId>& learned)
{
    if (slot < 0 || slot >= COUNT || !learnedSpell(id, learned)) return false;
    const int previous = slotOf(id);
    if (previous >= 0) std::swap(_slots[previous], _slots[slot]);
    else _slots[slot] = id;
    return true;
}
int ResearchSpellLoadout::slotOf(ResearchSpellId id) const
{
    if (id == ResearchSpellId::None) return -1;
    const auto it = std::find(_slots.begin(), _slots.end(), id);
    return it == _slots.end() ? -1 : static_cast<int>(it - _slots.begin());
}

bool SpellBurst::covers(SpellPoint center) const
{
    const float dx = center.x - position.x;
    const float dy = center.y - position.y;
    return dx * dx + dy * dy <= stats.radius * stats.radius;
}

int SpellBurst::directDamage() const
{
    return static_cast<int>(std::ceil(stats.damage));
}

bool ResearchSpellCasts::schedule(ResearchSpellId id, const SpellLevel& stats, SpellPoint position,
                                  CombatSource source)
{
    if (!std::isfinite(stats.damage) || !std::isfinite(stats.pulseInterval) || !std::isfinite(stats.castDelay) ||
        !std::isfinite(position.x) || !std::isfinite(position.y) || stats.castDelay < 0 ||
        id < ResearchSpellId::Fireball || id >= ResearchSpellId::Count || stats.damage <= 0 ||
        stats.pulses < 1 || stats.pulses > 16 || stats.pulseInterval < .05f || _casts.size() >= 64) return false;
    _casts.push_back({{id, stats, position, source, 0, _nextId++}, stats.castDelay});
    return true;
}
std::vector<SpellBurst> ResearchSpellCasts::advance(float delta)
{
    std::vector<SpellBurst> bursts;
    if (!std::isfinite(delta) || delta < 0) return bursts;
    for (auto& cast : _casts)
    {
        cast.remaining -= delta;
        while (cast.burst.pulse < cast.burst.stats.pulses && cast.remaining <= 0)
        {
            bursts.push_back(cast.burst);
            ++cast.burst.pulse;
            cast.remaining += cast.burst.stats.pulseInterval;
        }
    }
    _casts.erase(std::remove_if(_casts.begin(), _casts.end(), [](const auto& c) {
        return c.burst.pulse == c.burst.stats.pulses;
    }), _casts.end());
    return bursts;
}

void ResearchEnemyStatus::poison(float reduction, float duration)
{
    if (!std::isfinite(reduction) || !std::isfinite(duration) || reduction <= 0 || duration <= 0) return;
    _poisonReduction = std::max(_poisonReduction, std::clamp(reduction, 0.0f, .95f));
    _poison = std::max(_poison, duration);
}
void ResearchEnemyStatus::freeze(float duration) { _freeze = std::max(_freeze, duration); }
void ResearchEnemyStatus::lightning(float duration) { _lightning = std::max(_lightning, duration); }
void ResearchEnemyStatus::burn(float damage, float duration)
{
    _burnDamage = std::max(_burnDamage, damage);
    _burn = std::max(_burn, duration);
}
int ResearchEnemyStatus::advance(float delta)
{
    if (!std::isfinite(delta) || delta <= 0) return 0;
    _damageRemainder += _burnDamage * std::min(delta, _burn);
    const int damage = static_cast<int>(std::min<double>(std::floor(_damageRemainder), std::numeric_limits<int>::max()));
    _damageRemainder -= damage;
    _burn = std::max(0.0f, _burn - delta);
    _poison = std::max(0.0f, _poison - delta);
    _freeze = std::max(0.0f, _freeze - delta);
    _lightning = std::max(0.0f, _lightning - delta);
    if (_burn == 0) _burnDamage = 0;
    if (_poison == 0) _poisonReduction = 0;
    return damage;
}
float ResearchEnemyStatus::movementMultiplier() const { return _freeze > 0 ? 0 : _lightning > 0 ? .5f : 1; }
float ResearchEnemyStatus::attackMultiplier() const
{
    return _freeze > 0 ? 0 : std::min(_lightning > 0 ? .5f : 1.0f, _poison > 0 ? 1 - _poisonReduction : 1.0f);
}

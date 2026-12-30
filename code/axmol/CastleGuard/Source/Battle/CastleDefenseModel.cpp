#include "Battle/CastleDefenseModel.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <unordered_set>

namespace
{
constexpr float EXTRA_FLIGHT_DISTANCE = 360.0f;
constexpr std::size_t MAX_BOLTS = 128;

SpellPoint offsetTo(SpellPoint from, SpellPoint to)
{
    return {to.x - from.x, to.y - from.y};
}

float dot(SpellPoint a, SpellPoint b)
{
    return a.x * b.x + a.y * b.y;
}

SpellPoint unitDirection(SpellPoint offset, float length)
{
    return {offset.x / length, offset.y / length};
}

bool isAhead(const MagicBolt& bolt, SpellPoint offset)
{
    return dot(bolt.direction, offset) > 0 && dot(bolt.launchDirection, offset) > 0;
}

const DefenseTarget* retarget(const MagicBolt& bolt, float width,
                             const std::vector<DefenseTarget>& targets,
                             const std::unordered_set<MonsterInstanceId>& claimed)
{
    const DefenseTarget* best = nullptr;
    float bestDistance = bolt.remainingDistance;
    for (const auto& candidate : targets)
    {
        if (!candidate.id || claimed.count(candidate.id)) continue;
        const auto offset = offsetTo(bolt.position, candidate.position);
        if (!isAhead(bolt, offset)) continue;

        // The cross product with a unit direction gives the distance from the current flight line.
        const float offCourse = std::abs(offset.x * bolt.direction.y - offset.y * bolt.direction.x);
        if (offCourse > width) continue;
        const float distance = std::hypot(offset.x, offset.y);
        if (distance > bestDistance || (best && distance == bestDistance && candidate.id >= best->id)) continue;
        best = &candidate;
        bestDistance = distance;
    }
    return best;
}
}

void CastleDefenseModel::reset(CastleDefenseStats stats, SpellPoint left, SpellPoint right)
{
    _stats = stats;
    _stats.towers = std::clamp(_stats.towers, 0, 2);
    _stats.towerInterval = std::max(.1f, _stats.towerInterval);
    _towers[0] = left;
    _towers[1] = right;
    _cooldowns.fill(0);
    clearProjectiles();
}

std::optional<float> CastleDefenseModel::towerShotAge(int tower) const
{
    if (tower < 0 || tower >= _stats.towers || _cooldowns[tower] <= 0) return std::nullopt;
    return _stats.towerInterval - _cooldowns[tower];
}

float CastleDefenseModel::movementMultiplier(const DefenseTarget& target) const
{
    return target.grounded && _stats.lavaWidth > 0 && target.distanceToWall >= 0 &&
        target.distanceToWall <= _stats.lavaWidth ? 1 - std::clamp(_stats.lavaSlow, 0.0f, .95f) : 1;
}

std::vector<DefenseHit> CastleDefenseModel::advance(float delta, const std::vector<DefenseTarget>& targets, int busyTowers)
{
    std::vector<DefenseHit> hits;
    if (!std::isfinite(delta) || delta <= 0) return hits;

    std::unordered_set<MonsterInstanceId> claimed;
    for (const auto& bolt : _bolts)
        if (bolt.target) claimed.insert(bolt.target);

    const float travel = std::max(1.0f, _stats.boltSpeed) * delta;
    for (auto& bolt : _bolts)
    {
        const auto tracked = std::find_if(targets.begin(), targets.end(),
            [&](const auto& target) { return bolt.target && target.id == bolt.target; });
        const DefenseTarget* target = tracked == targets.end() ? nullptr : &*tracked;
        if (target)
        {
            const auto offset = offsetTo(bolt.position, target->position);
            if ((offset.x != 0 || offset.y != 0) && !isAhead(bolt, offset))
            {
                claimed.erase(bolt.target);
                target = nullptr;
            }
        }
        if (!target)
        {
            bolt.target = 0;
            target = retarget(bolt, _stats.retargetWidth, targets, claimed);
            if (target)
            {
                bolt.target = target->id;
                claimed.insert(bolt.target);
            }
        }

        const float step = std::min(travel, bolt.remainingDistance);
        if (target)
        {
            const auto offset = offsetTo(bolt.position, target->position);
            const float distance = std::hypot(offset.x, offset.y);
            if (distance <= step)
            {
                hits.push_back({target->id, static_cast<int>(std::ceil(_stats.towerDamage)), DamageKind::Magic});
                bolt.remainingDistance = 0;
                continue;
            }
            bolt.direction = unitDirection(offset, distance);
        }
        bolt.position.x += bolt.direction.x * step;
        bolt.position.y += bolt.direction.y * step;
        bolt.remainingDistance -= step;
    }
    _bolts.erase(std::remove_if(_bolts.begin(), _bolts.end(),
        [](const MagicBolt& bolt) { return bolt.remainingDistance <= 0; }), _bolts.end());

    // In-flight bolts get first pick of available targets before either tower fires.
    for (int tower = 0; tower < _stats.towers; ++tower)
    {
        auto& cooldown = _cooldowns[tower];
        cooldown = std::max(0.0f, cooldown - delta);
        if (tower < busyTowers || cooldown > 0 || _bolts.size() >= MAX_BOLTS) continue;

        const DefenseTarget* nearest = nullptr;
        for (const auto& candidate : targets)
        {
            if (!candidate.id || claimed.count(candidate.id)) continue;
            if (!nearest || candidate.priority > nearest->priority ||
                (candidate.priority == nearest->priority && (candidate.distanceToWall < nearest->distanceToWall ||
                 (candidate.distanceToWall == nearest->distanceToWall && candidate.id < nearest->id))))
                nearest = &candidate;
        }
        if (!nearest) continue;

        const auto origin = _towers[tower];
        const auto offset = offsetTo(origin, nearest->position);
        const float distance = std::hypot(offset.x, offset.y);
        const auto direction = distance > 0 ? unitDirection(offset, distance) : SpellPoint{1, 0};
        _bolts.push_back({origin, nearest->id, direction, direction, distance + EXTRA_FLIGHT_DISTANCE});
        claimed.insert(nearest->id);
        cooldown = _stats.towerInterval;
    }

    std::set<MonsterInstanceId> present;
    for (const auto& target : targets)
    {
        if (!target.grounded || _stats.lavaWidth <= 0 || target.distanceToWall < 0 ||
            target.distanceToWall > _stats.lavaWidth) continue;
        present.insert(target.id);
        float& remainder = _lavaRemainders[target.id];
        remainder += std::max(0.0f, _stats.lavaDamage) * delta;
        const int damage = static_cast<int>(std::min(99999.0f, std::floor(remainder)));
        remainder -= damage;
        if (damage > 0) hits.push_back({target.id, damage, DamageKind::Lava});
    }
    for (auto it = _lavaRemainders.begin(); it != _lavaRemainders.end();)
        if (!present.count(it->first)) it = _lavaRemainders.erase(it); else ++it;
    return hits;
}

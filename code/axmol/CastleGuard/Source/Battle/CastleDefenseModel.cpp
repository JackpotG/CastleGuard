#include "Battle/CastleDefenseModel.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace
{
float distance(SpellPoint a, SpellPoint b) { return std::hypot(a.x - b.x, a.y - b.y); }
}

void CastleDefenseModel::reset(CastleDefenseStats stats, SpellPoint left, SpellPoint right)
{
    _stats = stats;
    _stats.towers = std::clamp(_stats.towers, 0, 2);
    _towers[0] = left;
    _towers[1] = right;
    _cooldown = 0;
    _bolts.clear();
    _lavaRemainders.clear();
}

float CastleDefenseModel::movementMultiplier(const DefenseTarget& target) const
{
    return target.grounded && _stats.lavaWidth > 0 && target.distanceToWall >= 0 &&
        target.distanceToWall <= _stats.lavaWidth ? 1 - std::clamp(_stats.lavaSlow, 0.0f, .95f) : 1;
}

std::vector<DefenseHit> CastleDefenseModel::advance(float delta, const std::vector<DefenseTarget>& targets)
{
    std::vector<DefenseHit> hits;
    if (!std::isfinite(delta) || delta <= 0) return hits;
    _cooldown = std::max(0.0f, _cooldown - delta);
    if (_cooldown == 0 && _stats.towers > 0 && !targets.empty())
    {
        const auto nearest = std::min_element(targets.begin(), targets.end(), [](const auto& a, const auto& b) {
            return a.distanceToWall < b.distanceToWall || (a.distanceToWall == b.distanceToWall && a.id < b.id);
        });
        for (int i = 0; i < _stats.towers && _bolts.size() < 128; ++i)
            _bolts.push_back({_towers[i], nearest->id});
        _cooldown = std::max(.1f, _stats.towerInterval);
    }
    for (auto& bolt : _bolts)
    {
        const auto target = std::find_if(targets.begin(), targets.end(), [&](const auto& t) { return t.id == bolt.target; });
        if (target == targets.end()) { bolt.target = 0; continue; }
        const float d = distance(bolt.position, target->position);
        const float travel = std::max(1.0f, _stats.boltSpeed) * delta;
        if (d <= travel)
        {
            hits.push_back({target->id, static_cast<int>(std::ceil(_stats.towerDamage))});
            if (_stats.splashRatio > 0)
                for (const auto& other : targets)
                    if (other.id != target->id && distance(other.position, target->position) <= _stats.splashRadius)
                        hits.push_back({other.id, static_cast<int>(std::ceil(_stats.towerDamage * _stats.splashRatio)), true});
            bolt.target = 0;
        }
        else
        {
            bolt.position.x += (target->position.x - bolt.position.x) * travel / d;
            bolt.position.y += (target->position.y - bolt.position.y) * travel / d;
        }
    }
    _bolts.erase(std::remove_if(_bolts.begin(), _bolts.end(), [](const auto& b) { return !b.target; }), _bolts.end());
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
        if (damage > 0) hits.push_back({target.id, damage});
    }
    for (auto it = _lavaRemainders.begin(); it != _lavaRemainders.end();)
        if (!present.count(it->first)) it = _lavaRemainders.erase(it); else ++it;
    return hits;
}

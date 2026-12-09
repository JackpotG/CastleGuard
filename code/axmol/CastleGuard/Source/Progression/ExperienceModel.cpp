#include "Progression/ExperienceModel.h"

#include <algorithm>
#include <cmath>
#include <limits>

bool parseExperienceRules(const rapidjson::Value& json, ExperienceRules& rules)
{
    if (!json.IsObject()) return false;
    ExperienceRules parsed;
    const std::pair<const char*, int*> fields[]{{"perKill", &parsed.perKill}, {"clearBonus", &parsed.clearBonus},
        {"levelStep", &parsed.levelStep}};
    for (const auto& [key, target] : fields)
    {
        if (!json.HasMember(key) || !json[key].IsInt() || json[key].GetInt() < 0 || json[key].GetInt() > 99999) return false;
        *target = json[key].GetInt();
    }
    if (parsed.levelStep == 0) return false;
    rules = parsed;
    return true;
}
ExperienceModel::ExperienceModel(int total, ExperienceRules rules) : _total(std::max(0, total)), _rules(rules)
{
    _rules.levelStep = std::max(1, _rules.levelStep);
}
int ExperienceModel::grantBattle(int kills, bool victory, float bonus)
{
    const double base = static_cast<double>(std::max(0, kills)) * _rules.perKill + (victory ? _rules.clearBonus : 0);
    const double multiplier = std::isfinite(bonus) ? 1 + std::clamp(bonus, 0.0f, 10.0f) : 1;
    const int grant = static_cast<int>(std::min<double>(std::numeric_limits<int>::max() - _total, std::floor(base * multiplier)));
    _total += grant;
    return grant;
}
int ExperienceModel::level() const
{
    return 1 + static_cast<int>((std::sqrt(1 + 8.0 * _total / _rules.levelStep) - 1) / 2);
}
int ExperienceModel::intoLevel() const
{
    const int64_t n = level() - 1;
    return static_cast<int>(_total - static_cast<int64_t>(_rules.levelStep) * n * (n + 1) / 2);
}
int ExperienceModel::nextLevelCost() const
{
    return static_cast<int>(std::min<int64_t>(std::numeric_limits<int>::max(), static_cast<int64_t>(_rules.levelStep) * level()));
}

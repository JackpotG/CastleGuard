#include "Battle/CombatAbilities.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace
{
float bounded(float value, float maximum)
{
    return std::clamp(std::isfinite(value) ? value : 0.0f, 0.0f, maximum);
}
bool readParameter(const rapidjson::Value& value, const char* key, float maximum, float& result)
{
    if (!value.HasMember(key)) return true;
    const auto& item = value[key];
    if (!item.IsNumber() || !std::isfinite(item.GetDouble()) || item.GetDouble() < 0 || item.GetDouble() > maximum)
        return false;
    result = item.GetFloat();
    return true;
}
}

void CombatAbilities::mountReflection(DamageReflection parameters)
{
    parameters.flat = bounded(parameters.flat, 99999);
    parameters.ratio = bounded(parameters.ratio, 10);
    parameters.incomingRatio = bounded(parameters.incomingRatio, 10);
    _reflection = parameters;
}

bool isReflectionAttribute(const std::string& key)
{
    return key == "reflection_flat" || key == "reflection_ratio" || key == "reflection_incoming_ratio";
}

bool parseCombatAbilities(const rapidjson::Value& list, CombatAbilities& result, bool slotsOnly)
{
    if (!list.IsArray()) return false;
    CombatAbilities parsed;
    for (const auto& value : list.GetArray())
    {
        if (!value.IsObject() || !value.HasMember("id") || !value["id"].IsString() ||
            std::string(value["id"].GetString()) != "damage_reflection" || parsed.hasReflection()) return false;
        for (auto member = value.MemberBegin(); member != value.MemberEnd(); ++member)
        {
            const std::string key = member->name.GetString();
            if (key != "id" && (slotsOnly || (key != "flat" && key != "ratio" && key != "incomingRatio")))
                return false;
        }
        DamageReflection parameters;
        if (!readParameter(value, "flat", 99999, parameters.flat) ||
            !readParameter(value, "ratio", 10, parameters.ratio) ||
            !readParameter(value, "incomingRatio", 10, parameters.incomingRatio)) return false;
        parsed.mountReflection(parameters);
    }
    result = parsed;
    return true;
}

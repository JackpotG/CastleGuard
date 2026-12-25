#include "Battle/MonsterBalance.h"

#include "rapidjson/document.h"

#include <algorithm>
#include <cmath>

namespace
{
bool fail(std::string* error, const std::string& message)
{
    if (error) *error = message;
    return false;
}

bool readFloat(const rapidjson::Value& object, const char* key, float minimum, float maximum, float& output)
{
    auto member = object.FindMember(key);
    if (member == object.MemberEnd() || !member->value.IsNumber()) return false;
    const double number = member->value.GetDouble();
    if (!std::isfinite(number)) return false;
    output = static_cast<float>(number);
    return std::isfinite(output) && output >= minimum && output <= maximum;
}

bool readInt(const rapidjson::Value& object, const char* key, int minimum, int maximum, int& output)
{
    auto member = object.FindMember(key);
    if (member == object.MemberEnd() || !member->value.IsInt()) return false;
    output = member->value.GetInt();
    return output >= minimum && output <= maximum;
}
}  // namespace

MonsterReach MonsterReach::resolve(const MonsterParameters& p, float fieldDepth, float random01, bool airborne)
{
    const float ratio = p.stopRatioMin + (p.stopRatioMax - p.stopRatioMin) * std::clamp(random01, 0.f, 1.f);
    const float preferred = std::max(0.f, fieldDepth) * ratio;
    // 旧远程表用驻足线，旧游荡单位不受驻足线限制。近战旧表按脚底接触城墙处理。
    const float range = p.attackRange.value_or(airborne ? 2000.f : preferred);
    return {range, p.stopRatioMax > 0 ? std::min(preferred, range) : range};
}

float MonsterReach::travel(float distance) const
{
    return std::max(0.f, distance - stop);
}

bool MonsterReach::permits(float distance) const
{
    return distance <= limit + .001f;  // 斜向推进归一化后的浮点误差
}

bool MonsterBalance::loadFromJson(const std::string& json, std::string* error)
{
    rapidjson::Document document;
    document.Parse(json.c_str());
    if (json.empty() || document.HasParseError() || !document.IsObject() ||
        !document.HasMember("monsters") || !document["monsters"].IsObject())
        return fail(error, "monsters config must contain a monsters object");

    float baseSpeed = 0.0f;
    float baseBodyRadius = 0.0f;
    if (!readFloat(document, "baseSpeed", 1.0f, 500.0f, baseSpeed) ||
        !readFloat(document, "baseBodyRadius", 4.0f, 48.0f, baseBodyRadius))
        return fail(error, "monsters config baseSpeed or baseBodyRadius is invalid");

    const auto& monsters = document["monsters"];
    if (monsters.MemberCount() != TYPE_COUNT)
        return fail(error, "monsters config must contain every monster type exactly once");

    std::array<MonsterParameters, TYPE_COUNT> parsed{};
    for (size_t i = 0; i < TYPE_COUNT; ++i)
    {
        const std::string id{monsterTypeId(static_cast<MonsterType>(i))};
        auto member = monsters.FindMember(id.c_str());
        if (member == monsters.MemberEnd() || !member->value.IsObject())
            return fail(error, "missing monster type: " + id);
        const auto& value = member->value;
        MonsterParameters parameters;
        if (!readFloat(value, "maxHp", 1.0f, 999.0f, parameters.maxHp) ||
            !readFloat(value, "speedMultiplier", 0.1f, 10.0f, parameters.speedMultiplier) ||
            !readFloat(value, "bodyScale", 0.25f, 5.0f, parameters.bodyScale) ||
            !readInt(value, "actionPower", 0, 999, parameters.actionPower) ||
            !readFloat(value, "actionInterval", 0.05f, 60.0f, parameters.actionInterval) ||
            !readFloat(value, "stopRatioMin", 0.0f, 0.95f, parameters.stopRatioMin) ||
            !readFloat(value, "stopRatioMax", parameters.stopRatioMin, 0.95f, parameters.stopRatioMax) ||
            !readFloat(value, "knockbackFactor", 0.0f, 2.0f, parameters.knockbackFactor) ||
            !readInt(value, "coinDrop", 1, 100, parameters.coinDrop))
            return fail(error, "invalid monster attributes: " + id);
        if (static_cast<MonsterType>(i) == MonsterType::Buckler)
        {
            if (!readInt(value, "guardHits", 1, 20, parameters.guardHits))
                return fail(error, "buckler.guardHits must be an integer in [1,20]");
        }
        else if (value.HasMember("guardHits"))
            return fail(error, "only a buckler may have guardHits");
        if (value.HasMember("attackRange"))
        {
            float range = 0;
            if (!readFloat(value, "attackRange", 0, 2000, range))
                return fail(error, "invalid monster attackRange: " + id);
            parameters.attackRange = range;
        }
        if (value.HasMember("campaignMaxHp"))
        {
            float campaignHp = 0;
            if (!readFloat(value, "campaignMaxHp", 1.0f, 99999.0f, campaignHp))
                return fail(error, "invalid campaign max HP: " + id);
            parameters.campaignMaxHp = campaignHp;
        }
        const bool legacyReflection = value.HasMember("reflectionFlat") || value.HasMember("reflectionRatio") ||
                                      value.HasMember("reflectionIncomingRatio");
        if (value.HasMember("abilities"))
        {
            if (legacyReflection || !parseCombatAbilities(value["abilities"], parameters.abilities))
                return fail(error, "[DamageReflection] invalid monster abilities: " + id);
        }
        else if (legacyReflection)
        {
            DamageReflection reflection;
            if ((value.HasMember("reflectionFlat") && !readFloat(value, "reflectionFlat", 0, 99999, reflection.flat)) ||
                (value.HasMember("reflectionRatio") && !readFloat(value, "reflectionRatio", 0, 10, reflection.ratio)) ||
                (value.HasMember("reflectionIncomingRatio") && !readFloat(value, "reflectionIncomingRatio", 0, 10, reflection.incomingRatio)))
                return fail(error, "[DamageReflection] invalid legacy monster reflection: " + id);
            if (reflection.flat > 0 || reflection.ratio > 0 || reflection.incomingRatio > 0)
                parameters.abilities.mountReflection(reflection);
        }
        parsed[i] = parameters;
    }

    _defaultBaseSpeed = baseSpeed;
    _defaultBaseBodyRadius = baseBodyRadius;
    _defaultParameters = parsed;
    resetAll();
    if (error) error->clear();
    return true;
}

void MonsterBalance::setBaseSpeed(float value)
{
    _baseSpeed = std::clamp(value, 1.0f, 500.0f);
}

void MonsterBalance::setBaseBodyRadius(float value)
{
    _baseBodyRadius = std::clamp(value, 4.0f, 48.0f);
}

const MonsterParameters& MonsterBalance::parameters(MonsterType type) const
{
    return _parameters[indexOf(type)];
}

void MonsterBalance::setParameters(MonsterType type, const MonsterParameters& value)
{
    auto& attributes = _parameters[indexOf(type)];
    attributes = sanitize(value);
    attributes.guardHits = type == MonsterType::Buckler ? std::clamp(value.guardHits, 1, 20) : 0;
}

MonsterParameters MonsterBalance::parametersForLevel(MonsterType type, const LevelConfig* level,
                                                         float researchScale) const
{
    auto result = parameters(type);
    result.maxHp = level ? result.campaignMaxHp.value_or(result.maxHp * researchScale)
                         : result.maxHp * researchScale;
    if (!level) return result;
    const auto found = level->monsterOverrides.find(type);
    if (found == level->monsterOverrides.end()) return result;
    const auto& stats = found->second;
    result.maxHp = stats.maxHp.value_or(result.maxHp);
    result.speedMultiplier = stats.speedMultiplier.value_or(result.speedMultiplier);
    result.bodyScale = stats.bodyScale.value_or(result.bodyScale);
    result.actionPower = stats.actionPower.value_or(result.actionPower);
    result.actionInterval = stats.actionInterval.value_or(result.actionInterval);
    if (stats.attackRange) result.attackRange = stats.attackRange;
    result.knockbackFactor = stats.knockbackFactor.value_or(result.knockbackFactor);
    result.coinDrop = stats.coinDrop.value_or(result.coinDrop);
    return result;
}

float MonsterBalance::spawnSpeed(const MonsterParameters& parameters, float random01, float configuredSpeed) const
{
    if (configuredSpeed > 0.0f) return configuredSpeed;
    return _baseSpeed * parameters.speedMultiplier * (0.85f + random01 * 0.3f);
}

float MonsterBalance::spawnSpeed(MonsterType type, float random01, float configuredSpeed) const
{
    return spawnSpeed(parameters(type), random01, configuredSpeed);
}

float MonsterBalance::resolveKnockbackDistance(MonsterType type, float sourceDistance) const
{
    return std::max(0.0f, sourceDistance) * parameters(type).knockbackFactor;
}

void MonsterBalance::reset(MonsterType type)
{
    _parameters[indexOf(type)] = _defaultParameters[indexOf(type)];
}

void MonsterBalance::resetAll()
{
    _baseSpeed      = _defaultBaseSpeed;
    _baseBodyRadius = _defaultBaseBodyRadius;
    _parameters     = _defaultParameters;
}

const MonsterParameters& MonsterBalance::defaultParameters(MonsterType type) const
{
    return _defaultParameters[indexOf(type)];
}

size_t MonsterBalance::indexOf(MonsterType type)
{
    const size_t index = static_cast<size_t>(type);
    return index < TYPE_COUNT ? index : 0;
}

MonsterParameters MonsterBalance::sanitize(const MonsterParameters& value)
{
    MonsterParameters result = value;
    result.maxHp             = std::clamp(std::isfinite(result.maxHp) ? result.maxHp : 1.0f,
                                          1.0f, 999.0f);
    if (result.campaignMaxHp)
        result.campaignMaxHp = std::clamp(std::isfinite(*result.campaignMaxHp) ? *result.campaignMaxHp : 1.0f, 1.0f, 99999.0f);
    result.coinDrop          = std::clamp(result.coinDrop, 1, 100);
    result.speedMultiplier   = std::clamp(result.speedMultiplier, 0.1f, 10.0f);
    result.bodyScale         = std::clamp(result.bodyScale, 0.25f, 5.0f);
    result.actionPower       = std::clamp(result.actionPower, 0, 999);
    result.actionInterval    = std::clamp(result.actionInterval, 0.05f, 60.0f);
    if (result.attackRange) result.attackRange = std::clamp(*result.attackRange, 0.f, 2000.f);
    result.stopRatioMin      = std::clamp(result.stopRatioMin, 0.0f, 0.95f);
    result.stopRatioMax      = std::clamp(result.stopRatioMax, result.stopRatioMin, 0.95f);
    result.knockbackFactor   = std::clamp(result.knockbackFactor, 0.0f, 2.0f);
    return result;
}

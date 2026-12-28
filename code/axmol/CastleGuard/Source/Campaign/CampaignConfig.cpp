#include "Campaign/CampaignConfig.h"

#include "rapidjson/document.h"

#include <array>
#include <cmath>
#include <set>
#include <utility>
#include <type_traits>

namespace
{
constexpr std::array<std::string_view, static_cast<size_t>(MonsterType::Count)> MONSTER_IDS = {{
    "normal", "fast", "ranged", "shield", "bomber", "flyer", "healer",
    "splitter", "rager", "ghost", "summoner", "aegis", "boss", "buckler",
}};

bool validSpawnSide(const std::string& value)
{
    return value == "spawn" || value == "left" || value == "right";
}

bool fail(std::string* error, const std::string& message)
{
    if (error)
    {
        *error = message;
    }
    return false;
}
}  // namespace

std::optional<MonsterType> monsterTypeFromString(std::string_view value)
{
    for (size_t i = 0; i < MONSTER_IDS.size(); ++i)
        if (MONSTER_IDS[i] == value)
            return static_cast<MonsterType>(i);
    return std::nullopt;
}

std::string_view monsterTypeId(MonsterType type)
{
    const size_t index = static_cast<size_t>(type);
    return index < MONSTER_IDS.size() ? MONSTER_IDS[index] : std::string_view{};
}

std::string legacyLevelId(int stage)
{
    return std::string(stage < 10 ? "c1-0" : "c1-") + std::to_string(stage);
}

bool validCampaignId(std::string_view id)
{
    if (id.empty() || id.size() > 64) return false;
    for (const char c : id)
    {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '_')) return false;
    }
    return true;
}

std::vector<std::string> CampaignConfig::levelIds() const
{
    std::vector<std::string> ids;
    ids.reserve(_levels.size());
    for (const auto& level : _levels) ids.push_back(level.id);
    return ids;
}

std::set<std::string> LevelConfig::bossIds() const
{
    std::set<std::string> result;
    for (const auto& wave : waves)
        for (const auto& group : wave.groups)
        {
            if (group.types.empty())
            {
                if (isBossMonster(group.type)) result.emplace(monsterTypeId(group.type));
                continue;
            }
            for (const auto type : group.types)
                if (isBossMonster(type)) result.emplace(monsterTypeId(type));
        }
    return result;
}

Attendance LevelConfig::requiredAttendance(const std::set<std::string>& personalBossWins) const
{
    if (presence != Attendance::Free) return presence;
    for (const auto& id : bossIds())
        if (!personalBossWins.count(id)) return Attendance::Boss;
    return Attendance::Free;
}

int LevelConfig::configuredEnemyCount() const
{
    int result = 0;
    for (const auto& wave : waves)
    {
        for (const auto& group : wave.groups)
        {
            result += group.count;
        }
    }
    return result;
}

bool CampaignConfig::loadFromJson(const std::string& json, std::string* error)
{
    rapidjson::Document document;
    document.Parse(json.c_str());
    if (json.empty() || document.HasParseError() || !document.IsObject() ||
        !document.HasMember("levels") || !document["levels"].IsArray())
    {
        return fail(error, "root.levels must be an array");
    }

    int version = 1;
    if (document.HasMember("version"))
    {
        if (!document["version"].IsInt() || (document["version"].GetInt() != 1 && document["version"].GetInt() != 2))
            return fail(error, "campaign version must be 1 or 2");
        version = document["version"].GetInt();
    }
    std::vector<ChapterConfig> parsedChapters;
    std::set<std::string> chapterIds;
    if (version == 2)
    {
        if (!document.HasMember("chapters") || !document["chapters"].IsArray() || document["chapters"].Empty())
            return fail(error, "v2 campaign requires non-empty chapters");
        for (const auto& chapter : document["chapters"].GetArray())
        {
            if (!chapter.IsObject() || !chapter.HasMember("id") || !chapter["id"].IsString() ||
                !validCampaignId(chapter["id"].GetString()) || !chapter.HasMember("name") ||
                !chapter["name"].IsString() || chapter["name"].GetStringLength() == 0)
                return fail(error, "chapter requires a valid id and name");
            const std::string id = chapter["id"].GetString();
            if (!chapterIds.insert(id).second) return fail(error, "duplicate chapter id: " + id);
            parsedChapters.push_back({id, chapter["name"].GetString()});
        }
    }
    else
    {
        parsedChapters.push_back({"c1", "第一章 · 城下试炼"});
        chapterIds.insert("c1");
    }

    std::vector<LevelConfig> parsedLevels;
    std::set<std::string> levelIds;
    for (const auto& levelValue : document["levels"].GetArray())
    {
        if (!levelValue.IsObject() || !levelValue.HasMember("name") || !levelValue["name"].IsString() ||
            !levelValue.HasMember("clearCrystals") || !levelValue["clearCrystals"].IsInt() ||
            levelValue["clearCrystals"].GetInt() < 0 || !levelValue.HasMember("waves") ||
            !levelValue["waves"].IsArray() || levelValue["waves"].Empty())
        {
            return fail(error, "every level needs name, non-negative clearCrystals and non-empty waves");
        }

        LevelConfig level;
        level.name          = levelValue["name"].GetString();
        level.clearCrystals = levelValue["clearCrystals"].GetInt();
        if (version == 2)
        {
            if (!levelValue.HasMember("id") || !levelValue["id"].IsString() ||
                !validCampaignId(levelValue["id"].GetString()) || !levelValue.HasMember("chapter") ||
                !levelValue["chapter"].IsString() || !chapterIds.count(levelValue["chapter"].GetString()))
                return fail(error, "level requires a valid id and existing chapter");
            level.id = levelValue["id"].GetString();
            level.chapterId = levelValue["chapter"].GetString();
            if (!levelIds.insert(level.id).second) return fail(error, "duplicate level id: " + level.id);
            if (levelValue.HasMember("locked") && !levelValue["locked"].IsBool())
                return fail(error, "level locked must be boolean");
            level.locked = levelValue.HasMember("locked") && levelValue["locked"].GetBool();
        }
        else
        {
            level.id = legacyLevelId(static_cast<int>(parsedLevels.size()) + 1);
            level.chapterId = "c1";
            level.locked = true;
        }
        if (levelValue.HasMember("presence"))
        {
            const auto& v = levelValue["presence"];
            if (!v.IsString()) return fail(error, "level presence must be tutorial or story");
            const std::string_view value(v.GetString(), v.GetStringLength());
            if (value == "tutorial") level.presence = Attendance::Tutorial;
            else if (value == "story") level.presence = Attendance::Story;
            else return fail(error, "level presence must be tutorial or story");
        }
        // Legacy healthMultiplier/bossHealthMultiplier no longer influence combat.
        if (levelValue.HasMember("monsterOverrides"))
        {
            const auto& overrides = levelValue["monsterOverrides"];
            if (!overrides.IsObject()) return fail(error, "monsterOverrides must be an object");
            for (auto it = overrides.MemberBegin(); it != overrides.MemberEnd(); ++it)
            {
                const auto type = monsterTypeFromString(it->name.GetString());
                if (!type || !it->value.IsObject())
                    return fail(error, "invalid monster override type");
                MonsterStatOverride stats;
                const auto& fields = it->value;
                for (auto field = fields.MemberBegin(); field != fields.MemberEnd(); ++field)
                {
                    const std::string_view key(field->name.GetString(), field->name.GetStringLength());
                    if (key != "maxHp" && key != "speedMultiplier" && key != "bodyScale" &&
                        key != "actionPower" && key != "actionInterval" && key != "attackRange" &&
                        key != "knockbackFactor" && key != "coinDrop")
                        return fail(error, "unsupported monster override field");
                }
                const auto read = [&fields](const char* key, double min, double max, auto& target) {
                    if (!fields.HasMember(key)) return true;
                    const auto& value = fields[key];
                    using ValueType = typename std::decay_t<decltype(target)>::value_type;
                    if (!value.IsNumber() || !std::isfinite(value.GetDouble()) ||
                        value.GetDouble() < min || value.GetDouble() > max) return false;
                    if constexpr (std::is_same_v<ValueType, int>)
                        if (!value.IsInt()) return false;
                    target = static_cast<ValueType>(value.GetDouble());
                    return true;
                };
                if (!read("maxHp", 1, 99999, stats.maxHp) ||
                    !read("speedMultiplier", .1, 10, stats.speedMultiplier) ||
                    !read("bodyScale", .25, 5, stats.bodyScale) ||
                    !read("actionPower", 0, 999, stats.actionPower) ||
                    !read("actionInterval", .05, 60, stats.actionInterval) ||
                    !read("attackRange", 0, 2000, stats.attackRange) ||
                    !read("knockbackFactor", 0, 2, stats.knockbackFactor) ||
                    !read("coinDrop", 1, 100, stats.coinDrop))
                    return fail(error, "invalid monster override value");
                if (!level.monsterOverrides.emplace(*type, stats).second)
                    return fail(error, "duplicate monster override");
            }
        }
        for (const auto& waveValue : levelValue["waves"].GetArray())
        {
            if (!waveValue.IsObject() || !waveValue.HasMember("name") || !waveValue["name"].IsString() ||
                !waveValue.HasMember("groups") || !waveValue["groups"].IsArray() ||
                waveValue["groups"].Empty())
            {
                return fail(error, "every wave needs a name and non-empty groups");
            }

            WaveConfig wave;
            wave.name = waveValue["name"].GetString();
            if (waveValue.HasMember("restAfter"))
            {
                if (!waveValue["restAfter"].IsNumber() || waveValue["restAfter"].GetFloat() < 0.0f)
                {
                    return fail(error, "wave restAfter must be non-negative");
                }
                wave.restAfter = waveValue["restAfter"].GetFloat();
            }

            for (const auto& groupValue : waveValue["groups"].GetArray())
            {
                if (!groupValue.IsObject())
                {
                    return fail(error, "every group must be an object");
                }

                SpawnGroupConfig group;
                if (groupValue.HasMember("types"))
                {
                    if (groupValue.HasMember("type") || groupValue.HasMember("count") ||
                        !groupValue["types"].IsArray() || groupValue["types"].Empty())
                    {
                        return fail(error, "group types must be a non-empty array without type or count");
                    }
                    for (const auto& entry : groupValue["types"].GetArray())
                    {
                        if (!entry.IsString())
                            return fail(error, "group types must contain monster ids");
                        const auto type = monsterTypeFromString(entry.GetString());
                        if (!type)
                            return fail(error, "unknown monster type: " + std::string(entry.GetString()));
                        group.types.push_back(*type);
                    }
                    group.type  = group.types.front();
                    group.count = static_cast<int>(group.types.size());
                }
                else
                {
                    if (!groupValue.HasMember("type") || !groupValue["type"].IsString() ||
                        !groupValue.HasMember("count") || !groupValue["count"].IsInt() ||
                        groupValue["count"].GetInt() <= 0)
                    {
                        return fail(error, "every group needs a known type and positive count");
                    }
                    const auto type = monsterTypeFromString(groupValue["type"].GetString());
                    if (!type)
                        return fail(error, "unknown monster type: " + std::string(groupValue["type"].GetString()));
                    group.type  = *type;
                    group.count = groupValue["count"].GetInt();
                }
                if (groupValue.HasMember("interval"))
                {
                    if (!groupValue["interval"].IsNumber() || groupValue["interval"].GetFloat() <= 0.0f)
                    {
                        return fail(error, "group interval must be positive");
                    }
                    group.interval = groupValue["interval"].GetFloat();
                }
                if (groupValue.HasMember("delay"))
                {
                    if (!groupValue["delay"].IsNumber() || groupValue["delay"].GetFloat() < 0.0f)
                    {
                        return fail(error, "group delay must be non-negative");
                    }
                    group.delay = groupValue["delay"].GetFloat();
                }
                if (groupValue.HasMember("lane"))
                {
                    if (!groupValue["lane"].IsInt() || groupValue["lane"].GetInt() < -1)
                    {
                        return fail(error, "group lane must be -1 or greater");
                    }
                    group.lane = groupValue["lane"].GetInt();
                }
                if (groupValue.HasMember("from"))
                {
                    if (!groupValue["from"].IsString() || !validSpawnSide(groupValue["from"].GetString()))
                    {
                        return fail(error, "group from must be spawn, left or right");
                    }
                    group.from = groupValue["from"].GetString();
                }
                if (groupValue.HasMember("formation"))
                {
                    if (!groupValue["formation"].IsString())
                    {
                        return fail(error, "group formation must be scatter, row or column");
                    }
                    const std::string formation = groupValue["formation"].GetString();
                    if (formation == "row") group.pattern = SpawnPattern::Row;
                    else if (formation == "column") group.pattern = SpawnPattern::Column;
                    else if (formation != "scatter")
                    {
                        return fail(error, "group formation must be scatter, row or column");
                    }
                    if (group.pattern != SpawnPattern::Scatter && group.from != "spawn")
                    {
                        return fail(error, "row and column formations require spawn origin");
                    }
                }
                if (groupValue.HasMember("useConfiguredSpeed"))
                {
                    if (!groupValue["useConfiguredSpeed"].IsBool())
                        return fail(error, "group useConfiguredSpeed must be boolean");
                    group.useConfiguredSpeed = groupValue["useConfiguredSpeed"].GetBool();
                }
                if (groupValue.HasMember("configuredSpeed"))
                {
                    if (!groupValue["configuredSpeed"].IsNumber() ||
                        !std::isfinite(groupValue["configuredSpeed"].GetFloat()) ||
                        groupValue["configuredSpeed"].GetFloat() <= 0.0f)
                        return fail(error, "group configuredSpeed must be positive");
                    group.configuredSpeed = groupValue["configuredSpeed"].GetFloat();
                }
                if (group.useConfiguredSpeed && group.configuredSpeed <= 0.0f)
                    return fail(error, "group useConfiguredSpeed requires configuredSpeed");
                if (group.pattern == SpawnPattern::Row &&
                    (group.count > FORMATION_LANE_COUNT ||
                     (group.lane >= 0 && group.lane > FORMATION_LANE_COUNT - group.count)))
                {
                    return fail(error, "row formation must fit within the available lanes");
                }
                bool containsBoss = isBossMonster(group.type);
                for (const auto type : group.types) containsBoss = containsBoss || isBossMonster(type);
                if (!parseEliteSpec(groupValue, group.count, containsBoss, group.elite, error)) return false;
                wave.groups.push_back(std::move(group));
            }
            level.waves.push_back(std::move(wave));
        }
        if (!parseBattleRule(levelValue, level.rule, error)) return false;
        parsedLevels.push_back(std::move(level));
    }

    if (parsedLevels.empty())
    {
        return fail(error, "campaign must contain at least one level");
    }
    _levels = std::move(parsedLevels);
    _chapters = std::move(parsedChapters);
    if (error)
    {
        error->clear();
    }
    return true;
}

void CampaignConfig::useFallback()
{
    LevelConfig level;
    level.name          = "训练关";
    level.id            = "fallback-training";
    level.chapterId     = "fallback";
    level.clearCrystals = 1;
    WaveConfig wave;
    wave.name = "训练波";
    wave.groups.push_back(SpawnGroupConfig{MonsterType::Normal, 6, 0.9f, 0.0f, -1, "spawn"});
    level.waves.push_back(std::move(wave));
    _levels = {std::move(level)};
    _chapters = {{"fallback", "训练"}};
}

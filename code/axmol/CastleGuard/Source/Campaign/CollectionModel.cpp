#include "Campaign/CollectionModel.h"

#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

#include <string_view>

namespace
{
bool validType(MonsterType type)
{
    return static_cast<std::size_t>(type) < static_cast<std::size_t>(MonsterType::Count);
}

void writeTypes(rapidjson::Writer<rapidjson::StringBuffer>& writer, const char* key, const std::set<MonsterType>& types)
{
    writer.Key(key);
    writer.StartArray();
    for (const auto type : types)
    {
        const auto id = monsterTypeId(type);
        writer.String(id.data(), static_cast<rapidjson::SizeType>(id.size()));
    }
    writer.EndArray();
}

void readTypes(const rapidjson::Document& document, const char* key, std::set<MonsterType>& types)
{
    if (!document.HasMember(key) || !document[key].IsArray()) return;
    for (const auto& value : document[key].GetArray())
    {
        if (!value.IsString()) continue;
        const auto type = monsterTypeFromString(std::string_view(value.GetString(), value.GetStringLength()));
        if (type && validType(*type)) types.insert(*type);
    }
}
}  // namespace

CodexState CodexProgress::stateOf(MonsterType type) const
{
    if (collected.count(type)) return CodexState::Collected;
    return seen.count(type) ? CodexState::Seen : CodexState::Unseen;
}

CodexUpdate CollectionModel::settle(CodexProgress& progress, bool victory, const std::set<MonsterType>& encountered,
                                    const MonsterCodex& codex)
{
    CodexUpdate update;
    for (const auto type : encountered)
    {
        if (!validType(type)) continue;
        if (progress.seen.insert(type).second) update.newlySeen.push_back(type);
        if (!victory || !progress.collected.insert(type).second) continue;
        update.newlyCollected.push_back(type);
        const auto& reward = codex.entry(type).reward;
        update.reward.coins += reward.coins;
        update.reward.crystals += reward.crystals;
    }
    return update;
}

std::vector<MonsterType> CollectionModel::releases(MonsterType type)
{
    switch (type)
    {
    case MonsterType::Splitter: return {MonsterType::Fast};
    case MonsterType::Summoner: return {MonsterType::Normal};
    default: return {};
    }
}

CodexProgress CollectionModel::backfill(const std::set<std::string>& clearedLevelIds,
                                        const std::vector<LevelConfig>& levels)
{
    CodexProgress progress;
    const auto add = [&](MonsterType type) {
        if (!validType(type)) return;
        progress.collected.insert(type);
        for (const auto released : releases(type)) progress.collected.insert(released);
    };
    for (const auto& level : levels)
    {
        if (!clearedLevelIds.count(level.id)) continue;
        for (const auto& wave : level.waves)
            for (const auto& group : wave.groups)
            {
                if (group.types.empty()) add(group.type);
                for (const auto type : group.types) add(type);
            }
    }
    progress.seen = progress.collected;
    return progress;
}

std::string CollectionModel::encode(const CodexProgress& progress)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    writer.StartObject();
    writeTypes(writer, "seen", progress.seen);
    writeTypes(writer, "collected", progress.collected);
    writer.EndObject();
    return buffer.GetString();
}

CodexProgress CollectionModel::decode(const std::string& text)
{
    CodexProgress progress;
    rapidjson::Document document;
    document.Parse(text.c_str());
    if (document.HasParseError() || !document.IsObject()) return progress;
    readTypes(document, "seen", progress.seen);
    readTypes(document, "collected", progress.collected);
    progress.seen.insert(progress.collected.begin(), progress.collected.end());
    return progress;
}

#include "Battle/MonsterCatalog.h"

#include "Battle/MonsterCodex.h"

#include <algorithm>
#include <bitset>

MonsterEntry monsterEntry(MonsterType type)
{
    const auto& entry = MonsterCodex::shared().entry(type);
    return {entry.name.c_str(), entry.tactic.c_str(), entry.note.c_str()};
}

CodexState shownState(CodexState actual, MonsterType type, bool teaching)
{
    return teaching && type == MonsterType::Buckler ? CodexState::Collected : actual;
}

CodexLines MonsterCatalog::lines(CodexState state, const Sighting& sighting)
{
    constexpr const char* unknown = "？";
    CodexLines result;
    if (state == CodexState::Unseen) return result;
    result.portrait = true;
    if (state == CodexState::Seen)
    {
        result.name = "？？？";
        result.first = std::string("初遇  ·  ") + unknown;
        result.tactic = result.note = unknown;
        return result;
    }
    const auto info = monsterEntry(sighting.type);
    result.collected = true;
    result.name = info.name;
    result.first = sighting.stage ? "初遇  ·  第 " + std::to_string(sighting.stage) + " 关  " + sighting.place
                                  : "初遇地点待考";
    result.tactic = info.tactic;
    result.note = info.note;
    return result;
}

MonsterCatalog::MonsterCatalog(const std::vector<LevelConfig>& levels)
{
    constexpr auto count = static_cast<size_t>(MonsterType::Count);
    std::bitset<count> known;
    const auto record = [&](MonsterType type, size_t stage) {
        const auto index = static_cast<size_t>(type);
        if (index >= count || known.test(index)) return;
        known.set(index);
        std::string place;
        if (stage)
        {
            place = levels[stage - 1].name;
            const auto separator = place.find(" · ");
            if (separator != std::string::npos) place.erase(0, separator + std::string(" · ").size());
        }
        _sections[isBossMonster(type) ? 1 : 0].push_back({type, static_cast<int>(stage), std::move(place)});
    };
    for (size_t i = 0; i < levels.size(); ++i)
        for (const auto& wave : levels[i].waves)
            for (const auto& group : wave.groups)
            {
                if (!_flank && group.from != "spawn") _flank = i + 1;
                if (group.types.empty()) record(group.type, i + 1);
                for (const auto type : group.types) record(type, i + 1);
            }
    for (size_t i = 0; i < count; ++i)
        record(static_cast<MonsterType>(i), 0);  // 已有造型、尚未排入关卡的类型也有独立槽位。
}

size_t MonsterCatalog::pageCount(bool bosses) const
{
    return std::max<size_t>(1, (entries(bosses).size() + pageSize - 1) / pageSize);
}

const MonsterCatalog::Sighting* MonsterCatalog::slot(bool bosses, size_t page, size_t cell) const
{
    if (page >= pageCount(bosses) || cell >= pageSize) return nullptr;
    const auto& set = entries(bosses);
    const size_t index = page * pageSize + cell;
    return index < set.size() ? &set[index] : nullptr;
}

#include "Battle/MonsterCodex.h"

#include "rapidjson/document.h"

#include <set>

namespace
{
bool fail(std::string* error, const std::string& message)
{
    if (error) *error = message;
    return false;
}

// 按字符（不是字节）计数；UTF-8 的后续字节以 10 开头。
std::size_t characters(const std::string& text)
{
    std::size_t count = 0;
    for (const unsigned char byte : text)
        if ((byte & 0xC0) != 0x80) ++count;
    return count;
}

bool validText(const rapidjson::Value& object, const char* key, std::size_t limit, std::string& output)
{
    const auto member = object.FindMember(key);
    if (member == object.MemberEnd() || !member->value.IsString()) return false;
    std::string text(member->value.GetString(), member->value.GetStringLength());
    const auto count = characters(text);
    if (count == 0 || count > limit) return false;
    if (text.front() == ' ' || text.back() == ' ') return false;
    for (const unsigned char byte : text)
        if (byte < 0x20 || byte == 0x7F) return false;
    output = std::move(text);
    return true;
}

bool validReward(const rapidjson::Value& object, const char* key, int& output)
{
    const auto member = object.FindMember(key);
    if (member == object.MemberEnd() || !member->value.IsInt()) return false;
    output = member->value.GetInt();
    return output >= 0 && output <= MonsterCodex::REWARD_LIMIT;
}

// 对象必须恰好含有 allowed 里的成员，多一个或少一个都算损坏，避免写错字段名却悄悄用默认值。
bool exactMembers(const rapidjson::Value& object, const std::set<std::string>& allowed)
{
    if (!object.IsObject() || object.MemberCount() != allowed.size()) return false;
    for (auto it = object.MemberBegin(); it != object.MemberEnd(); ++it)
        if (!allowed.count(it->name.GetString())) return false;
    return true;
}
}  // namespace

MonsterCodex::MonsterCodex()
{
    const auto set = [this](MonsterType type, const char* name, const char* tactic, const char* note) {
        _entries[static_cast<std::size_t>(type)] = {name, tactic, note, {}};
    };
    set(MonsterType::Normal, "普通怪", "贴墙才会抬爪，趁它挥下前把它击退。", "第一次站上城墙，我只看见两眼火光。");
    set(MonsterType::Fast, "快速怪", "它会越过前排，先拦下跑得最快的那只。", "守钟人还没喊完第二声，它就赶过了同伴。");
    set(MonsterType::Ranged, "远程怪", "它会在远处停步，举弓时就要还击。", "那天没有怪物抵达墙根，门上却钉满了箭。");
    set(MonsterType::Buckler, "持盾兵", "连射击碎木盾，再攻击本体。魔法可以穿盾。", "裂缝里露出一只眼睛。弓手又搭上了一支箭。");
    set(MonsterType::Shield, "魔封盾兵", "青色光障免疫物理伤害，用法术破封再射。", "第一支箭在青光里折了，第二支也是。");
    set(MonsterType::Ghost, "幽灵怪", "隐身时箭会穿过，等它现身再射。", "哨兵盯着一双蓝眼睛，直到雾里空无一物。");
    set(MonsterType::Bomber, "自爆怪", "撞墙时会爆炸，趁引信还远就拦住它。", "匠人从裂开的墙砖里，挑出半截焦黑的引信。");
    set(MonsterType::Flyer, "飞行怪", "它出手前会短暂悬停，瞄准双翼之间。", "树梢的影子停了，老弓手说，就是现在。");
    set(MonsterType::Splitter, "分裂怪", "它倒下后会分裂，留意两侧的小怪。", "我在名册上划掉一笔，又添了两笔。");
    set(MonsterType::Aegis, "护符怪", "金环能挡一次伤害，击破后继续追射。", "金光碎了。城头有人喊，别松弦！");
    set(MonsterType::Summoner, "召唤怪", "先打持杖的召唤怪，阻止它不断增兵。", "每当紫色的杖尖亮起，远处就又多了脚步声。");
    set(MonsterType::Healer, "治疗怪", "它能为附近同伴疗伤，优先瞄准白十字。", "白光从队尾闪过。刚才跛着的那只跑了起来。");
    set(MonsterType::Rager, "狂暴怪", "它伤得越重跑得越快，集中火力逐个击破。", "挨了一箭后，它脚下的尘土反倒扬得更高。");
    set(MonsterType::Boss, "雾冠领主", "它举起双拳时集中射击，小心三道冠焰。", "雾里露出王冠的那天，守钟人敲了三声急钟。");
}

const MonsterCodexEntry& MonsterCodex::entry(MonsterType type) const
{
    static const MonsterCodexEntry unknown{"待考", "", "", {}};
    const auto index = static_cast<std::size_t>(type);
    return index < _entries.size() ? _entries[index] : unknown;
}

MonsterCodex& MonsterCodex::shared()
{
    static MonsterCodex codex;
    return codex;
}

bool MonsterCodex::loadFromJson(const std::string& json, std::string* error)
{
    rapidjson::Document document;
    document.Parse(json.c_str());
    if (json.empty() || document.HasParseError() || !document.IsObject() || !document.HasMember("monsters") ||
        !document["monsters"].IsObject())
        return fail(error, "monsters config must contain a monsters object");

    // 先解析到副本，全部通过才替换，失败时保持原值。
    auto parsed = _entries;
    const auto& monsters = document["monsters"];
    for (std::size_t i = 0; i < parsed.size(); ++i)
    {
        const std::string id{monsterTypeId(static_cast<MonsterType>(i))};
        const auto monster = monsters.FindMember(id.c_str());
        if (monster == monsters.MemberEnd() || !monster->value.IsObject()) continue;  // 缺的类型由 MonsterBalance 报错
        const auto codex = monster->value.FindMember("codex");
        if (codex == monster->value.MemberEnd()) continue;  // 旧表没有图鉴文字，沿用默认
        const auto& value = codex->value;
        const bool rewarded = value.IsObject() && value.HasMember("reward");
        std::set<std::string> fields{"name", "tactic", "note"};
        if (rewarded) fields.insert("reward");
        auto& entry = parsed[i];
        if (!exactMembers(value, fields) || !validText(value, "name", NAME_LIMIT, entry.name) ||
            !validText(value, "tactic", LINE_LIMIT, entry.tactic) || !validText(value, "note", LINE_LIMIT, entry.note))
            return fail(error, "invalid monster codex text: " + id);
        entry.reward = {};
        if (rewarded)
        {
            const auto& reward = value["reward"];
            if (!exactMembers(reward, {"coins", "crystals"}) || !validReward(reward, "coins", entry.reward.coins) ||
                !validReward(reward, "crystals", entry.reward.crystals))
                return fail(error, "invalid monster codex reward: " + id);
        }
    }
    _entries = std::move(parsed);
    if (error) error->clear();
    return true;
}

#include "Battle/ModifierBalance.h"

#include "rapidjson/document.h"

#include <cmath>
#include <set>
#include <utility>

namespace
{
using Limit = ModifierBalance::Limit;

bool fail(std::string* error, const std::string& message)
{
    if (error) *error = message;
    return false;
}

const Limit* findLimit(std::string_view key)
{
    for (const auto& limit : ModifierBalance::limits())
        if (key == limit.key) return &limit;
    return nullptr;
}

// 读取 object 里的一个数值，范围取自 limits() 里 path 对应的行。
bool readNumber(const rapidjson::Value& object, const char* member, const std::string& path, double& output)
{
    const Limit* limit = findLimit(path);
    auto found = object.FindMember(member);
    if (!limit || found == object.MemberEnd() || !found->value.IsNumber()) return false;
    const double number = found->value.GetDouble();
    if (!std::isfinite(number) || number < limit->minimum || number > limit->maximum) return false;
    output = number;
    return true;
}

bool readFloat(const rapidjson::Value& object, const char* member, const std::string& path, float& output)
{
    double number = 0;
    if (!readNumber(object, member, path, number)) return false;
    output = static_cast<float>(number);
    return true;
}

bool readInt(const rapidjson::Value& object, const char* member, const std::string& path, int& output)
{
    double number = 0;
    auto found = object.FindMember(member);
    if (found == object.MemberEnd() || !found->value.IsInt() || !readNumber(object, member, path, number)) return false;
    output = found->value.GetInt();
    return true;
}

bool readText(const rapidjson::Value& object, ModifierText& output)
{
    auto name = object.FindMember("name");
    auto summary = object.FindMember("summary");
    if (name == object.MemberEnd() || !name->value.IsString() || name->value.GetStringLength() == 0 ||
        summary == object.MemberEnd() || !summary->value.IsString() || summary->value.GetStringLength() == 0)
        return false;
    output = {name->value.GetString(), summary->value.GetString()};
    return true;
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

ModifierBalance::ModifierBalance()
{
    _affixText[static_cast<size_t>(EliteAffix::Giant)] = {"巨化", "生命与体型大幅提高，移动较慢"};
    _affixText[static_cast<size_t>(EliteAffix::Swift)] = {"迅捷", "移动与行动更快"};
    _affixText[static_cast<size_t>(EliteAffix::Regen)] = {"再生", "一段时间未受伤后持续回血，集火击杀"};
    _affixText[static_cast<size_t>(EliteAffix::Command)] = {"号令", "范围内同伴移动更快、伤害更高，应优先击杀"};
    _ruleText[static_cast<size_t>(BattleRule::Flank)] = {"双翼夹击", "部分敌人从左右两翼入场"};
    _ruleText[static_cast<size_t>(BattleRule::ManaSurge)] = {"魔力涌动", "魔力回复加快，鼓励多放法术"};
    _ruleText[static_cast<size_t>(BattleRule::Headwind)] = {"逆风弹道", "箭矢飞得更慢，需要预判走位"};
    _ruleText[static_cast<size_t>(BattleRule::Reinforce)] = {"精英增援", "每波开始额外出现带词缀的精英"};
    _challengeText[static_cast<size_t>(ChallengeKind::SpellLimit)] = {"限用法术", "法术施放不超过 {target} 次"};
    _challengeText[static_cast<size_t>(ChallengeKind::TimeLimit)] = {"限时通关", "在 {target} 秒内通关"};
    _challengeText[static_cast<size_t>(ChallengeKind::CommandFirst)] = {"斩首号令", "不让任何号令精英抵达城墙"};
}

const std::array<ModifierBalance::Limit, 15>& ModifierBalance::limits()
{
    static const std::array<Limit, 15> table = {{
        {"affixes.giant.hpScale", 1.0, 10.0},
        {"affixes.giant.bodyScale", 1.0, 2.0},
        {"affixes.giant.speedScale", 0.3, 1.0},
        {"affixes.swift.speedScale", 1.0, 3.0},
        {"affixes.swift.intervalScale", 0.2, 1.0},
        {"affixes.regen.idleSeconds", 0.5, 30.0},
        {"affixes.regen.healPerSecond", 0.01, 1.0},
        {"affixes.command.radius", 40.0, 400.0},
        {"affixes.command.speedScale", 1.0, 2.0},
        {"affixes.command.powerScale", 1.0, 3.0},
        {"eliteCoinBonus", 0.0, 20.0},
        {"rules.flank.every", 1.0, 20.0},
        {"rules.manaSurge.regenScale", 1.0, 5.0},
        {"rules.headwind.arrowSpeedScale", 0.3, 1.0},
        {"rules.reinforce.perWave", 1.0, 5.0},
    }};
    return table;
}

const ModifierText& ModifierBalance::text(EliteAffix affix) const
{
    return _affixText[static_cast<size_t>(affix) % ELITE_AFFIX_COUNT];
}

const ModifierText& ModifierBalance::text(BattleRule rule) const
{
    return _ruleText[static_cast<size_t>(rule) % BATTLE_RULE_COUNT];
}

const ModifierText& ModifierBalance::text(ChallengeKind kind) const
{
    return _challengeText[static_cast<size_t>(kind) % CHALLENGE_KIND_COUNT];
}

std::string ModifierBalance::challengeSummary(const ChallengeSpec& challenge) const
{
    std::string summary = text(challenge.kind).summary;
    const std::string token = "{target}";
    const auto at = summary.find(token);
    if (at != std::string::npos) summary.replace(at, token.size(), std::to_string(challenge.target));
    return summary;
}

bool ModifierBalance::loadFromJson(const std::string& json, std::string* error)
{
    rapidjson::Document document;
    document.Parse(json.c_str());
    if (json.empty() || document.HasParseError() || !document.IsObject())
        return fail(error, "modifiers config must be a JSON object");

    // 先解析到副本，全部通过才替换，失败时保持原值。
    ModifierBalance parsed;
    for (auto it = document.MemberBegin(); it != document.MemberEnd(); ++it)
    {
        const std::string key = it->name.GetString();
        if (key != "_comment" && key != "affixes" && key != "eliteCoinBonus" && key != "rules" && key != "challenges")
            return fail(error, "unknown modifiers section: " + key);
    }
    if (!document.HasMember("affixes") || !document["affixes"].IsObject() || !document.HasMember("rules") ||
        !document["rules"].IsObject() || !document.HasMember("challenges") || !document["challenges"].IsObject())
        return fail(error, "modifiers config needs affixes, rules and challenges");
    if (!readInt(document, "eliteCoinBonus", "eliteCoinBonus", parsed._eliteCoinBonus))
        return fail(error, "invalid eliteCoinBonus");

    const auto& affixes = document["affixes"];
    const auto& rules = document["rules"];
    const auto& challenges = document["challenges"];
    if (affixes.MemberCount() != ELITE_AFFIX_COUNT - 1 || rules.MemberCount() != BATTLE_RULE_COUNT - 1 ||
        challenges.MemberCount() != CHALLENGE_KIND_COUNT - 1)
        return fail(error, "modifiers config must define every affix, rule and challenge exactly once");

    const auto affix = [&](EliteAffix id, std::set<std::string> fields) -> const rapidjson::Value* {
        auto found = affixes.FindMember(std::string(eliteAffixId(id)).c_str());
        if (found == affixes.MemberEnd()) return nullptr;
        fields.insert({"name", "summary"});
        if (!exactMembers(found->value, fields) || !readText(found->value, parsed._affixText[static_cast<size_t>(id)]))
            return nullptr;
        return &found->value;
    };
    const auto rule = [&](BattleRule id, std::set<std::string> fields) -> const rapidjson::Value* {
        auto found = rules.FindMember(std::string(battleRuleId(id)).c_str());
        if (found == rules.MemberEnd()) return nullptr;
        fields.insert({"name", "summary"});
        if (!exactMembers(found->value, fields) || !readText(found->value, parsed._ruleText[static_cast<size_t>(id)]))
            return nullptr;
        return &found->value;
    };

    const auto* giant = affix(EliteAffix::Giant, {"hpScale", "bodyScale", "speedScale"});
    const auto* swift = affix(EliteAffix::Swift, {"speedScale", "intervalScale"});
    const auto* regen = affix(EliteAffix::Regen, {"idleSeconds", "healPerSecond"});
    const auto* command = affix(EliteAffix::Command, {"radius", "speedScale", "powerScale"});
    if (!giant || !swift || !regen || !command) return fail(error, "invalid elite affix definition");
    if (!readFloat(*giant, "hpScale", "affixes.giant.hpScale", parsed._giant.hpScale) ||
        !readFloat(*giant, "bodyScale", "affixes.giant.bodyScale", parsed._giant.bodyScale) ||
        !readFloat(*giant, "speedScale", "affixes.giant.speedScale", parsed._giant.speedScale) ||
        !readFloat(*swift, "speedScale", "affixes.swift.speedScale", parsed._swift.speedScale) ||
        !readFloat(*swift, "intervalScale", "affixes.swift.intervalScale", parsed._swift.intervalScale) ||
        !readFloat(*regen, "idleSeconds", "affixes.regen.idleSeconds", parsed._regen.idleSeconds) ||
        !readFloat(*regen, "healPerSecond", "affixes.regen.healPerSecond", parsed._regen.healPerSecond) ||
        !readFloat(*command, "radius", "affixes.command.radius", parsed._command.radius) ||
        !readFloat(*command, "speedScale", "affixes.command.speedScale", parsed._command.speedScale) ||
        !readFloat(*command, "powerScale", "affixes.command.powerScale", parsed._command.powerScale))
        return fail(error, "elite affix value is outside the allowed range");

    const auto* flank = rule(BattleRule::Flank, {"every"});
    const auto* surge = rule(BattleRule::ManaSurge, {"regenScale"});
    const auto* headwind = rule(BattleRule::Headwind, {"arrowSpeedScale"});
    const auto* reinforce = rule(BattleRule::Reinforce, {"perWave", "monster"});
    if (!flank || !surge || !headwind || !reinforce) return fail(error, "invalid battle rule definition");
    if (!readInt(*flank, "every", "rules.flank.every", parsed._flank.every) ||
        !readFloat(*surge, "regenScale", "rules.manaSurge.regenScale", parsed._manaSurge.regenScale) ||
        !readFloat(*headwind, "arrowSpeedScale", "rules.headwind.arrowSpeedScale", parsed._headwind.arrowSpeedScale) ||
        !readInt(*reinforce, "perWave", "rules.reinforce.perWave", parsed._reinforce.perWave))
        return fail(error, "battle rule value is outside the allowed range");
    const auto monster = reinforce->FindMember("monster");
    const auto reinforcement = monster->value.IsString() ? monsterTypeFromString(monster->value.GetString())
                                                         : std::nullopt;
    if (!reinforcement || *reinforcement == MonsterType::Boss)
        return fail(error, "reinforce monster must be a known non-boss type");
    parsed._reinforce.monster = *reinforcement;

    for (std::size_t i = 1; i < CHALLENGE_KIND_COUNT; ++i)
    {
        const std::string id{challengeKindId(static_cast<ChallengeKind>(i))};
        auto found = challenges.FindMember(id.c_str());
        if (found == challenges.MemberEnd() || !exactMembers(found->value, {"name", "summary"}) ||
            !readText(found->value, parsed._challengeText[i]))
            return fail(error, "invalid challenge definition: " + id);
    }
    *this = std::move(parsed);
    if (error) error->clear();
    return true;
}

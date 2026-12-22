#include "Campaign/LevelModifiers.h"

#include <algorithm>
#include <array>

namespace
{
constexpr std::array<std::string_view, ELITE_AFFIX_COUNT> AFFIX_IDS = {{"", "giant", "swift", "regen", "command"}};
constexpr std::array<std::string_view, BATTLE_RULE_COUNT> RULE_IDS = {
    {"", "flank", "manaSurge", "headwind", "reinforce"}};
constexpr std::array<std::string_view, CHALLENGE_KIND_COUNT> CHALLENGE_IDS = {
    {"", "spellLimit", "timeLimit", "commandFirst"}};

template <typename Enum, std::size_t N>
std::optional<Enum> fromId(const std::array<std::string_view, N>& ids, std::string_view value)
{
    // 下标 0 是 None，没有 id，不能被配表引用。
    for (std::size_t i = 1; i < N; ++i)
        if (ids[i] == value)
            return static_cast<Enum>(i);
    return std::nullopt;
}

template <std::size_t N, typename Enum>
std::string_view idOf(const std::array<std::string_view, N>& ids, Enum value)
{
    const std::size_t index = static_cast<std::size_t>(value);
    return index < N ? ids[index] : std::string_view{};
}

bool fail(std::string* error, const std::string& message)
{
    if (error) *error = message;
    return false;
}
}  // namespace

std::optional<EliteAffix> eliteAffixFromString(std::string_view value)
{
    return fromId<EliteAffix>(AFFIX_IDS, value);
}
std::string_view eliteAffixId(EliteAffix affix) { return idOf(AFFIX_IDS, affix); }

std::optional<BattleRule> battleRuleFromString(std::string_view value)
{
    return fromId<BattleRule>(RULE_IDS, value);
}
std::string_view battleRuleId(BattleRule rule) { return idOf(RULE_IDS, rule); }

std::optional<ChallengeKind> challengeKindFromString(std::string_view value)
{
    return fromId<ChallengeKind>(CHALLENGE_IDS, value);
}
std::string_view challengeKindId(ChallengeKind kind) { return idOf(CHALLENGE_IDS, kind); }

ChallengeLimits challengeLimits(ChallengeKind kind)
{
    switch (kind)
    {
    case ChallengeKind::SpellLimit: return {0, 20};
    case ChallengeKind::TimeLimit: return {30, 900};
    case ChallengeKind::CommandFirst: return {0, 0};
    default: return {0, 0};
    }
}

bool EliteSpec::covers(int spawnIndex, int groupCount) const
{
    if (!active() || groupCount <= 0 || spawnIndex < 0 || spawnIndex >= groupCount) return false;
    const int elites = std::min(count, groupCount);
    // 第 k 只精英落在 (k+1)*组大小/(精英数+1) 处：n≤组大小时严格递增，三只怪里一只精英落在中间那只。
    for (int k = 0; k < elites; ++k)
        if ((k + 1) * groupCount / (elites + 1) == spawnIndex) return true;
    return false;
}

bool parseEliteSpec(const rapidjson::Value& group, int groupCount, bool containsBoss, EliteSpec& result,
                    std::string* error)
{
    if (!group.HasMember("elite"))
    {
        result = {};
        return true;
    }
    const auto& value = group["elite"];
    if (!value.IsObject()) return fail(error, "group elite must be an object");
    for (auto it = value.MemberBegin(); it != value.MemberEnd(); ++it)
    {
        const std::string_view key(it->name.GetString(), it->name.GetStringLength());
        if (key != "affix" && key != "count") return fail(error, "unsupported elite field");
    }
    if (!value.HasMember("affix") || !value["affix"].IsString())
        return fail(error, "group elite requires an affix id");
    const auto affix = eliteAffixFromString(value["affix"].GetString());
    if (!affix) return fail(error, "unknown elite affix: " + std::string(value["affix"].GetString()));
    if (!value.HasMember("count") || !value["count"].IsInt() || value["count"].GetInt() < 1 ||
        value["count"].GetInt() > groupCount)
        return fail(error, "group elite count must be between 1 and the group size");
    if (containsBoss) return fail(error, "boss groups cannot carry elite affixes");
    result = {*affix, value["count"].GetInt()};
    return true;
}

bool parseBattleRule(const rapidjson::Value& level, BattleRule& result, std::string* error)
{
    if (!level.HasMember("rule"))
    {
        result = BattleRule::None;
        return true;
    }
    if (!level["rule"].IsString()) return fail(error, "level rule must be a rule id");
    const auto rule = battleRuleFromString(level["rule"].GetString());
    if (!rule) return fail(error, "unknown battle rule: " + std::string(level["rule"].GetString()));
    result = *rule;
    return true;
}

bool parseChallenge(const rapidjson::Value& level, bool hasCommander, ChallengeSpec& result, std::string* error)
{
    if (!level.HasMember("challenge"))
    {
        result = {};
        return true;
    }
    const auto& value = level["challenge"];
    if (!value.IsObject()) return fail(error, "level challenge must be an object");
    for (auto it = value.MemberBegin(); it != value.MemberEnd(); ++it)
    {
        const std::string_view key(it->name.GetString(), it->name.GetStringLength());
        if (key != "kind" && key != "target") return fail(error, "unsupported challenge field");
    }
    if (!value.HasMember("kind") || !value["kind"].IsString())
        return fail(error, "level challenge requires a kind");
    const auto kind = challengeKindFromString(value["kind"].GetString());
    if (!kind) return fail(error, "unknown challenge kind: " + std::string(value["kind"].GetString()));
    const auto limits = challengeLimits(*kind);
    int target = limits.minimum;
    if (value.HasMember("target"))
    {
        if (!value["target"].IsInt()) return fail(error, "challenge target must be an integer");
        target = value["target"].GetInt();
    }
    else if (limits.minimum != limits.maximum)
    {
        return fail(error, "challenge target is required");
    }
    if (target < limits.minimum || target > limits.maximum)
        return fail(error, "challenge target is outside the allowed range");
    if (*kind == ChallengeKind::CommandFirst && !hasCommander)
        return fail(error, "commandFirst challenge needs a group with the command affix");
    result = {*kind, target};
    return true;
}

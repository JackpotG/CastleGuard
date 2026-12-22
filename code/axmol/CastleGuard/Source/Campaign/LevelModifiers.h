#pragma once

#include "rapidjson/document.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

// 关卡配表里的三类可选“变化”：精英词缀、战场规则、挑战目标。
// 这里只放它们在配表里的身份（id、范围、解析），数值强度在 Battle/ModifierBalance（modifiers.json）。
// 不依赖 Axmol，策划工具 campaign_schema.py 镜像同一组 id 和范围，由测试互相对照。

enum class EliteAffix
{
    None,
    Giant,    // 巨化：生命与体型更大，移速略低
    Swift,    // 迅捷：移速与行动频率更高
    Regen,    // 再生：一段时间未受伤后回血
    Command,  // 号令：周围同伴获得强化，必须优先击杀
    Count,
};

enum class BattleRule
{
    None,
    Flank,      // 双翼夹击：一部分敌人改从左右两翼入场
    ManaSurge,  // 魔力涌动：魔力回复加快
    Headwind,   // 逆风弹道：箭速降低，需要预判
    Reinforce,  // 精英增援：每波开始额外出现带词缀的精英
    Count,
};

enum class ChallengeKind
{
    None,
    SpellLimit,    // 法术施放次数不超过目标
    TimeLimit,     // 目标秒数内通关
    CommandFirst,  // 不让任何号令精英抵达城墙
    Count,
};

inline constexpr std::size_t ELITE_AFFIX_COUNT = static_cast<std::size_t>(EliteAffix::Count);
inline constexpr std::size_t BATTLE_RULE_COUNT = static_cast<std::size_t>(BattleRule::Count);
inline constexpr std::size_t CHALLENGE_KIND_COUNT = static_cast<std::size_t>(ChallengeKind::Count);

// None 没有 id；从字符串解析时 None 不是合法取值。
std::optional<EliteAffix> eliteAffixFromString(std::string_view value);
std::string_view eliteAffixId(EliteAffix affix);
std::optional<BattleRule> battleRuleFromString(std::string_view value);
std::string_view battleRuleId(BattleRule rule);
std::optional<ChallengeKind> challengeKindFromString(std::string_view value);
std::string_view challengeKindId(ChallengeKind kind);

struct ChallengeLimits
{
    int minimum = 0;
    int maximum = 0;
};
ChallengeLimits challengeLimits(ChallengeKind kind);

// 一组怪里有几只是精英。位置在组内均匀分布，同一份配表每次出现的位置一致。
struct EliteSpec
{
    EliteAffix affix = EliteAffix::None;
    int count = 0;

    bool active() const { return affix != EliteAffix::None && count > 0; }
    bool covers(int spawnIndex, int groupCount) const;
};

struct ChallengeSpec
{
    ChallengeKind kind = ChallengeKind::None;
    int target = 0;

    bool active() const { return kind != ChallengeKind::None; }
};

// 解析与校验。失败时写入 error 并返回 false，不修改输出。
bool parseEliteSpec(const rapidjson::Value& group, int groupCount, bool containsBoss, EliteSpec& result,
                    std::string* error);
bool parseBattleRule(const rapidjson::Value& level, BattleRule& result, std::string* error);
// hasCommander：本关是否至少有一组带号令词缀（“斩首号令”没有目标就永远无法达成）。
bool parseChallenge(const rapidjson::Value& level, bool hasCommander, ChallengeSpec& result, std::string* error);

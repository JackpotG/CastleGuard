#pragma once

#include "Campaign/CampaignConfig.h"

#include <array>
#include <string>

// 精英词缀、战场规则与挑战目标的数值强度和显示文案，唯一来源是 Content/config/modifiers.json。
// 关卡里引用哪个词缀、规则、挑战由 waves.json 决定（见 Campaign/LevelModifiers）。
// 构造出的默认值与生产配表一致，测试和配表损坏时的回退都不依赖文件。
struct GiantParameters
{
    float hpScale = 2.5f;     // 生命倍数
    float bodyScale = 1.35f;  // 体型倍数
    float speedScale = 0.85f; // 移速倍数
};

struct SwiftParameters
{
    float speedScale = 1.5f;     // 移速倍数
    float intervalScale = 0.7f;  // 行动间隔倍数（越小越频繁）
};

struct RegenParameters
{
    float idleSeconds = 2.5f;    // 连续多久未受伤后开始回血
    float healPerSecond = 0.12f; // 每秒回复生命上限的比例
};

struct CommandParameters
{
    float radius = 150.0f;      // 号令范围（像素）
    float speedScale = 1.2f;    // 范围内同伴移速倍数
    float powerScale = 1.25f;   // 范围内同伴伤害倍数
};

struct FlankParameters
{
    int every = 3;  // 每隔几只出生线上的普通出怪，有一只改走侧翼
};

struct ManaSurgeParameters
{
    float regenScale = 2.0f;  // 魔力回复倍数
};

struct HeadwindParameters
{
    float arrowSpeedScale = 0.7f;  // 箭矢飞行速度倍数
};

struct ReinforceParameters
{
    int perWave = 1;                           // 每波开始额外出现的精英数
    MonsterType monster = MonsterType::Normal; // 增援精英的怪物类型
};

struct ModifierText
{
    std::string name;
    std::string summary;
};

class ModifierBalance
{
public:
    ModifierBalance();

    // 失败时保持当前值不变。
    bool loadFromJson(const std::string& json, std::string* error = nullptr);

    const GiantParameters& giant() const { return _giant; }
    const SwiftParameters& swift() const { return _swift; }
    const RegenParameters& regen() const { return _regen; }
    const CommandParameters& command() const { return _command; }
    int eliteCoinBonus() const { return _eliteCoinBonus; }
    const FlankParameters& flank() const { return _flank; }
    const ManaSurgeParameters& manaSurge() const { return _manaSurge; }
    const HeadwindParameters& headwind() const { return _headwind; }
    const ReinforceParameters& reinforce() const { return _reinforce; }

    const ModifierText& text(EliteAffix affix) const;
    const ModifierText& text(BattleRule rule) const;
    const ModifierText& text(ChallengeKind kind) const;
    // 挑战文案里的 {target} 换成关卡配置的目标值。
    std::string challengeSummary(const ChallengeSpec& challenge) const;

    // 策划工具镜像的数值范围；key 是该数值在 modifiers.json 里的路径，如 "affixes.giant.hpScale"。
    struct Limit
    {
        const char* key;
        double minimum;
        double maximum;
    };
    static const std::array<Limit, 15>& limits();

private:
    GiantParameters _giant;
    SwiftParameters _swift;
    RegenParameters _regen;
    CommandParameters _command;
    int _eliteCoinBonus = 2;
    FlankParameters _flank;
    ManaSurgeParameters _manaSurge;
    HeadwindParameters _headwind;
    ReinforceParameters _reinforce;
    std::array<ModifierText, ELITE_AFFIX_COUNT> _affixText;
    std::array<ModifierText, BATTLE_RULE_COUNT> _ruleText;
    std::array<ModifierText, CHALLENGE_KIND_COUNT> _challengeText;
};

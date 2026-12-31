#pragma once

#include "Campaign/CampaignConfig.h"

#include <array>
#include <cstddef>
#include <string>

// 首次收录一种怪物时发放的奖励。数值由策划配置，默认 0。
struct CodexReward
{
    int coins = 0;
    int crystals = 0;
    bool any() const { return coins > 0 || crystals > 0; }
};

struct MonsterCodexEntry
{
    std::string name;    // 手记、首遇提示、急信和首领血条显示的名字
    std::string tactic;  // 一句应对战法
    std::string note;    // 守城人的见闻
    CodexReward reward;
};

// 手记文字与收录奖励的唯一来源是 Content/config/monsters.json 里每个怪物的 codex。
// 构造出的默认值与生产配表一致，测试和配表损坏时的回退都不依赖文件。
// 旧表没有 codex 时沿用默认值；写了就必须完整合法，否则整份拒绝并保持当前值。
class MonsterCodex
{
public:
    // 文字长度上限按字符计，工作台与保存校验使用同一组数值。
    static constexpr std::size_t NAME_LIMIT = 10;
    static constexpr std::size_t LINE_LIMIT = 40;
    static constexpr int REWARD_LIMIT = 9999;

    MonsterCodex();

    bool loadFromJson(const std::string& json, std::string* error = nullptr);
    const MonsterCodexEntry& entry(MonsterType type) const;

    // 进程内唯一的一份，供 monsterEntry() 使用。只在启动时加载一次，
    // 之后只读；已经取到的文字指针在下次加载前保持有效。
    static MonsterCodex& shared();

private:
    std::array<MonsterCodexEntry, static_cast<std::size_t>(MonsterType::Count)> _entries;
};

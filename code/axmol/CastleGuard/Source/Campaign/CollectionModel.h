#pragma once

#include "Battle/MonsterCodex.h"
#include "Campaign/CampaignConfig.h"

#include <set>
#include <string>
#include <vector>

// 守城手记里每种怪物的三种状态。
enum class CodexState
{
    Unseen,     // 没有遇见过：手记里只有一个锁定的空格
    Seen,       // 在某一局里登场过（失败的一局也算）：只能看到样子，其余信息是问号
    Collected,  // 在通关的一局里登场并被清完：完整记录
};

// 玩家存档里的图鉴进度。收录的怪物一定也遇见过。
struct CodexProgress
{
    std::set<MonsterType> seen;
    std::set<MonsterType> collected;

    CodexState stateOf(MonsterType type) const;
    bool operator==(const CodexProgress& other) const = default;
};

// 一局结算新增了什么。界面和结算动画只读它，不自己再算。
struct CodexUpdate
{
    std::vector<MonsterType> newlySeen;       // 本局第一次遇见，含这一局直接收录的
    std::vector<MonsterType> newlyCollected;  // 本局第一次收录
    CodexReward reward;                       // 新收录的奖励合计

    bool changed() const { return !newlySeen.empty() || !newlyCollected.empty(); }
};

// 图鉴的纯规则：不依赖引擎和磁盘。战斗只如实报告登场过哪些怪，收录与否由这里判定。
class CollectionModel
{
public:
    // 失败的一局只让登场过的怪物变成“遇见”。通关意味着所有波次清完，
    // 这一局登场过的怪物一律收录，不再追究死因（自爆、分裂的子体同样算）。
    static CodexUpdate settle(CodexProgress& progress, bool victory, const std::set<MonsterType>& encountered,
                              const MonsterCodex& codex);

    // 旧档没有图鉴记录：已通关关卡的配表里出现过的怪物，连同它们会放出的子体，视为已收录。
    static CodexProgress backfill(const std::set<std::string>& clearedLevelIds, const std::vector<LevelConfig>& levels);

    // 存档文字。读取时容忍缺字段、未知名字和多余内容，并保证收录的怪物也算遇见过。
    static std::string encode(const CodexProgress& progress);
    static CodexProgress decode(const std::string& text);

    // 这种怪物战中会放出的其他类型：分裂怪裂出快速怪，召唤怪召出普通怪。
    static std::vector<MonsterType> releases(MonsterType type);
};

#pragma once

#include "Campaign/CampaignConfig.h"
#include "Campaign/CollectionModel.h"
#include <array>
#include <string>

struct MonsterEntry
{
    const char* name;
    const char* tactic;
    const char* note;
};

// 手记、首遇引导与调试菜单读取同一份名称和战法。关卡号随波次配置变化。
MonsterEntry monsterEntry(MonsterType type);

// 手记里一格怪物按状态显示什么。样子遇见过就看得到，其余信息收录后才显示，否则是问号。
struct CodexLines
{
    bool portrait = false;   // 画出怪物的样子
    bool collected = false;  // 完整记录：有战法、见闻，可以试射
    std::string name, first, tactic, note;
};

// 手记教学要演示持盾兵的木盾，而它第 13 关才登场。教学期间这一页按完整记录显示，
// 只改变显示，不写任何存档，教学结束后恢复真实状态。
CodexState shownState(CodexState actual, MonsterType type, bool teaching);

class MonsterCatalog
{
public:
    struct Sighting
    {
        MonsterType type;
        int stage = 0;
        std::string place;
    };

    explicit MonsterCatalog(const std::vector<LevelConfig>& levels);
    const std::vector<Sighting>& entries(bool bosses) const { return _sections[bosses ? 1 : 0]; }
    static constexpr size_t columns = 4;
    static constexpr size_t pageSize = columns * 4;
    size_t firstFlankStage() const { return _flank; }
    size_t pageCount(bool bosses) const;
    const Sighting* slot(bool bosses, size_t page, size_t cell) const;
    static CodexLines lines(CodexState state, const Sighting& sighting);

private:
    std::array<std::vector<Sighting>, 2> _sections;
    size_t _flank = 0;
};

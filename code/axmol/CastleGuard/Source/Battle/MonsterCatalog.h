#pragma once

#include "Campaign/CampaignConfig.h"
#include <array>

struct MonsterEntry
{
    const char* name;
    const char* tactic;
    const char* note;
};

// 手记、首遇引导与调试菜单读取同一份名称和战法。关卡号随波次配置变化。
MonsterEntry monsterEntry(MonsterType type);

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

private:
    std::array<std::vector<Sighting>, 2> _sections;
    size_t _flank = 0;
};

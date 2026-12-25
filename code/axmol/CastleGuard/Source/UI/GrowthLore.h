#pragma once

#include <map>
#include <string>

// 同名火球在研究树和旧技能表中是两个条目。只读表现字段，不修改成长规则、消费或存档。
class GrowthLore
{
public:
    static const GrowthLore& shared();
    GrowthLore(const std::string& workshopJson, const std::string& towerJson);

    std::string workshop(const std::string& id, bool legacySkill) const;
    std::string buff(const std::string& id) const;
    std::string tier(int tier) const;
    std::string part(int part) const;
    std::string miracle(int branch, int node) const;
    std::string prayer() const;

private:
    std::string line(const std::string& key) const;
    std::map<std::string, std::string> _entries;
};

#pragma once

#include "rapidjson/document.h"

struct ExperienceRules { int perKill = 1, clearBonus = 10, levelStep = 100; };
bool parseExperienceRules(const rapidjson::Value& json, ExperienceRules& rules);

class ExperienceModel
{
public:
    explicit ExperienceModel(int total = 0, ExperienceRules rules = {});
    int grantBattle(int kills, bool victory, float bonus);
    int total() const { return _total; }
    int level() const;
    int intoLevel() const;
    int nextLevelCost() const;
private:
    int _total = 0;
    ExperienceRules _rules;
};

#pragma once

#include "Battle/CombatDamage.h"
#include "rapidjson/document.h"

#include <optional>
#include <string>

// 挂载状态独立于数值：即使三个数值都为 0，也可以明确持有反伤能力。
class CombatAbilities
{
public:
    bool hasReflection() const { return _reflection.has_value(); }
    DamageReflection reflection() const { return _reflection.value_or(DamageReflection{}); }
    void mountReflection(DamageReflection parameters);
    void removeReflection() { _reflection.reset(); }

private:
    std::optional<DamageReflection> _reflection;
};

bool isReflectionAttribute(const std::string& key);
// 怪物内联参数；升级节点只声明挂载，参数由逐级 effects 提供。
bool parseCombatAbilities(const rapidjson::Value& list, CombatAbilities& result, bool slotsOnly = false);

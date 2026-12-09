#include "Progression/ProgressionTypes.h"
#include "Battle/CombatDamage.h"

#include "rapidjson/document.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <regex>
#include <set>
#include <utility>

namespace
{
constexpr std::array<const char*, static_cast<size_t>(SkillId::Count)> SKILL_KEYS = {
    "fireball", "freeze", "arrow_rain", "lightning"};

SkillId skillIdFromKey(const char* key)
{
    for (size_t i = 0; i < SKILL_KEYS.size(); ++i)
    {
        if (std::string(key) == SKILL_KEYS[i])
        {
            return static_cast<SkillId>(i);
        }
    }
    return SkillId::Count;
}

}

bool validUpgradeDefinition(const UpgradeDefinition& definition)
{
    if (definition.key.empty() || definition.name.empty() || definition.costs.empty() ||
        definition.costs.size() > UpgradeDefinition::MAX_CONFIGURED_LEVELS || definition.initialLevel < 0 ||
        definition.initialLevel > definition.configuredLevels() ||
        !validResearchSpell(definition.spell, definition.configuredLevels()))
        return false;
    if (!std::all_of(definition.costs.begin(), definition.costs.end(), [](int cost) { return cost > 0; }))
        return false;
    if ((definition.levelMode != UpgradeLevelMode::Finite && definition.levelMode != UpgradeLevelMode::Infinite) ||
        definition.costIncrement < 0 || (definition.isInfinite() && definition.effects.empty())) return false;
    if (definition.spell.present() && (definition.track != UpgradeTrack::Magic || definition.isInfinite())) return false;
    const auto validValues = [&](const std::vector<float>& values) {
        return values.size() == definition.costs.size() + 1 &&
            std::all_of(values.begin(), values.end(), [](float v) { return std::isfinite(v); });
    };
    if (definition.effects.empty())
    {
        if (definition.spell.present()) return true;
        const bool allowZero = definition.key == "precision" || definition.key == "mana_flow" || definition.key == "wall_armor";
        return validValues(definition.values) && std::all_of(definition.values.begin(), definition.values.end(),
            [allowZero](float value) { return value > 0 || (allowZero && value == 0); });
    }
    return std::all_of(definition.effects.begin(), definition.effects.end(), [&](const UpgradeEffect& effect) {
        const auto growth = effect.growth;
        if (!std::isfinite(growth.value) || std::abs(growth.value) > 99999 ||
            (growth.type != UpgradeGrowthType::Linear && growth.type != UpgradeGrowthType::Exponential) ||
            (growth.type == UpgradeGrowthType::Exponential && growth.value <= 0) ||
            (definition.isInfinite() && growth.type == UpgradeGrowthType::Linear &&
                effect.operation == "multiply" && growth.value < 0)) return false;
        return (!isReflectionAttribute(effect.attribute) || definition.abilities.hasReflection()) &&
            validValues(effect.values) && (effect.operation != "multiply" ||
                std::all_of(effect.values.begin(), effect.values.end(), [](float value) { return value > 0; })) &&
            (effect.operation == "set" || effect.operation == "add" ||
            effect.operation == "multiply");
    });
}

std::vector<UpgradeRequirement> upgradeRequirements(const UpgradeDefinition& definition)
{
    if (!definition.prerequisites.empty()) return definition.prerequisites;
    if (definition.prerequisite != UpgradeId::None) return {{definition.prerequisite, definition.requiredLevel}};
    return {};
}

std::vector<SkillId> skillRequirements(const SkillDefinition& definition)
{
    if (!definition.prerequisites.empty()) return definition.prerequisites;
    if (definition.prerequisite != SkillId::Count) return {definition.prerequisite};
    return {};
}

bool validUpgradeTree(const std::vector<UpgradeDefinition>& upgrades)
{
    for (size_t i = 0; i < upgrades.size(); ++i)
    {
        const auto& node = upgrades[i];
        if (node.id != static_cast<UpgradeId>(i) || !validUpgradeDefinition(node) || node.unlockStage < 0)
            return false;
        const auto requirements = upgradeRequirements(node);
        if (requirements.empty() && node.requiredLevel != 0) return false;
        if (node.treeRow < 0 || node.treeRow > 16 || !std::isfinite(node.treeX) ||
            node.treeX < 0.12f || node.treeX > 0.88f ||
            (requirements.empty() && node.treeRow != 0))
            return false;
        for (size_t j = 0; j < i; ++j)
            if (node.key == upgrades[j].key || (node.track == upgrades[j].track &&
                node.treeRow == upgrades[j].treeRow && std::abs(node.treeX - upgrades[j].treeX) < 0.18f - 1e-6f))
                return false;
        std::set<UpgradeId> seen;
        for (const auto& requirement : requirements)
        {
            const size_t parent = static_cast<size_t>(requirement.id);
            if (parent >= upgrades.size() || parent == i || !seen.insert(requirement.id).second ||
                requirement.level <= 0 || requirement.level > upgrades[parent].maxLevel() ||
                upgrades[parent].track != node.track || upgrades[parent].treeRow >= node.treeRow)
                return false;
        }
    }
    // Visit every incoming edge; every facility uses the same dependency rules.
    std::vector<int> visited(upgrades.size());
    const std::function<bool(size_t)> visit = [&](size_t index) {
        if (visited[index] != 0) return visited[index] == 2;
        visited[index] = 1;
        for (const auto& requirement : upgradeRequirements(upgrades[index]))
            if (!visit(static_cast<size_t>(requirement.id))) return false;
        visited[index] = 2;
        return true;
    };
    for (size_t i = 0; i < upgrades.size(); ++i)
        if (!visit(i)) return false;
    return true;
}

int wallDamageAfterArmor(int rawDamage, int armor)
{
    return damageAfterArmor(rawDamage, armor);
}

bool validResearchTree(const std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)>& skills)
{
    for (size_t i = 0; i < skills.size(); ++i)
    {
        const auto& node = skills[i];
        if (node.id != static_cast<SkillId>(i) || node.key.empty() || node.name.empty() ||
            node.treeRow < 0 || node.treeRow > 16 || !std::isfinite(node.treeX) ||
            node.treeX < 0.12f || node.treeX > 0.88f || node.unlockStage < 0 || node.unlockCost < 0)
            return false;
        if ((node.defaultUnlocked && (node.unlockStage > 0 || node.unlockCost > 0)) ||
            (!node.defaultUnlocked && (node.unlockStage > 0) == (node.unlockCost > 0)))
            return false;
        if (skillRequirements(node).empty() && node.treeRow != 0) return false;
        for (size_t j = 0; j < i; ++j)
        {
            if (node.treeRow == skills[j].treeRow && std::abs(node.treeX - skills[j].treeX) < 0.18f - 1e-6f)
                return false;
        }
        std::set<SkillId> seen;
        for (const auto prerequisite : skillRequirements(node))
        {
            const size_t parentIndex = static_cast<size_t>(prerequisite);
            if (parentIndex >= skills.size() || !seen.insert(prerequisite).second ||
                skills[parentIndex].treeRow >= node.treeRow || node.defaultUnlocked)
                return false;
            const auto& parent = skills[parentIndex];
            if (node.unlockStage > 0 && !parent.defaultUnlocked &&
                (parent.unlockStage <= 0 || parent.unlockStage > node.unlockStage))
                return false;
        }
    }
    return true;
}

bool parseSkillCatalog(const std::string& json, std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)>& skills)
{
    rapidjson::Document doc;
    doc.Parse(json.c_str());
    if (doc.HasParseError() || !doc.IsObject() || !doc.HasMember("skills") || !doc["skills"].IsArray()) return false;
    auto parsedSkills = skills;
    std::array<bool, static_cast<size_t>(SkillId::Count)> seen{};
    bool valid = true;
    for (const auto& item : doc["skills"].GetArray())
    {
        if (!item.IsObject() || !item.HasMember("id") || !item["id"].IsString())
        {
            valid = false;
            break;
        }
        const SkillId id = skillIdFromKey(item["id"].GetString());
        if (id == SkillId::Count || seen[static_cast<size_t>(id)] ||
            !item.HasMember("name") || !item["name"].IsString() ||
            !item.HasMember("description") || !item["description"].IsString() ||
            (item.HasMember("lockedDescription") && !item["lockedDescription"].IsString()) ||
            !item.HasMember("unlockCost") || !item["unlockCost"].IsInt() ||
            !item.HasMember("defaultUnlocked") || !item["defaultUnlocked"].IsBool() ||
            !item.HasMember("unlockStage") || !item["unlockStage"].IsInt() ||
            !item.HasMember("treeRow") || !item["treeRow"].IsInt() ||
            !item.HasMember("treeX") || !item["treeX"].IsNumber())
        {
            valid = false;
            break;
        }
        std::vector<SkillId> parents;
        if (item.HasMember("prerequisites"))
        {
            if (!item["prerequisites"].IsArray() ||
                (item.HasMember("requires") && (!item["requires"].IsString() || item["requires"].GetStringLength() > 0)))
            { valid = false; break; }
            for (const auto& requirement : item["prerequisites"].GetArray())
            {
                if (!requirement.IsObject() || !requirement.HasMember("id") || !requirement["id"].IsString() ||
                    !requirement.HasMember("level") || !requirement["level"].IsInt() || requirement["level"].GetInt() != 1)
                { valid = false; break; }
                const auto parent = skillIdFromKey(requirement["id"].GetString());
                if (parent == SkillId::Count) { valid = false; break; }
                parents.push_back(parent);
            }
        }
        else if (item.HasMember("requires") && item["requires"].IsString())
        {
            const std::string key = item["requires"].GetString();
            if (!key.empty())
            {
                const auto parent = skillIdFromKey(key.c_str());
                if (parent == SkillId::Count) { valid = false; break; }
                parents.push_back(parent);
            }
        }
        else { valid = false; break; }
        if (!valid) break;
        if (item.HasMember("icon") && (!item["icon"].IsString() ||
            !std::regex_match(item["icon"].GetString(), std::regex("[a-z][a-z0-9_]{0,63}")))) return false;
        parsedSkills[static_cast<size_t>(id)] = SkillDefinition{
            id, item["id"].GetString(), item["name"].GetString(), item["description"].GetString(),
            item["unlockCost"].GetInt(), item["defaultUnlocked"].GetBool(),
            item["unlockStage"].GetInt(), item["treeRow"].GetInt(),
            item["treeX"].GetFloat(),
            !item.HasMember("prerequisites") && !parents.empty() ? parents.front() : SkillId::Count,
            item.HasMember("prerequisites") ? std::move(parents) : std::vector<SkillId>{}};
        parsedSkills[static_cast<size_t>(id)].icon = item.HasMember("icon") ? item["icon"].GetString() : "";
        if (item.HasMember("lockedDescription"))
            parsedSkills[static_cast<size_t>(id)].lockedDescription = item["lockedDescription"].GetString();
        seen[static_cast<size_t>(id)] = true;
    }
    if (!valid || !std::all_of(seen.begin(), seen.end(), [](bool value) { return value; }) ||
        !validResearchTree(parsedSkills)) return false;
    skills = std::move(parsedSkills);
    return true;
}

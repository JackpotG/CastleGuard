#include "UI/GrowthLore.h"
#include "Oath/OathCosts.h"

#include "axmol.h"
#include "rapidjson/document.h"

const GrowthLore& GrowthLore::shared()
{
    auto* files = ax::FileUtils::getInstance();
    static const GrowthLore lore(files->getStringFromFile("config/upgrades.json"),
                                 files->getStringFromFile("config/oath.json"));
    return lore;
}

GrowthLore::GrowthLore(const std::string& workshopJson, const std::string& towerJson)
{
    const auto remember = [this](const std::string& key, const rapidjson::Value& raw) {
        if (!raw.IsString()) return;
        const std::string text(raw.GetString(), raw.GetStringLength());
        if (text.find_first_not_of(" \t\r\n") == std::string::npos || text.find_first_of("\n\r") != std::string::npos ||
            text.find('\0') != std::string::npos) return;
        _entries.emplace(key, text);
    };
    const auto readTable = [&](const rapidjson::Document& doc, const char* name, const std::string& prefix) {
        if (!doc.IsObject() || !doc.HasMember(name) || !doc[name].IsObject()) return;
        const auto& table = doc[name];
        for (auto item = table.MemberBegin(); item != table.MemberEnd(); ++item)
            remember(prefix + item->name.GetString(), item->value);
    };
    rapidjson::Document workshop, tower;
    workshop.Parse(workshopJson.c_str());
    tower.Parse(towerJson.c_str());
    for (const std::string group : {"upgrades", "skills"})
    {
        const auto* key = group.c_str();
        if (!workshop.IsObject() || !workshop.HasMember(key) || !workshop[key].IsArray()) continue;
        for (const auto& item : workshop[key].GetArray())
            if (item.IsObject() && item.HasMember("id") && item["id"].IsString() && item.HasMember("lore"))
                remember(group + "." + item["id"].GetString(), item["lore"]);
    }
    readTable(workshop, "runBuffLore", "buff.");
    readTable(tower, "lore", "oath.");
}

std::string GrowthLore::line(const std::string& key) const
{
    const auto it = _entries.find(key);
    return it == _entries.end() ? "" : it->second;
}

std::string GrowthLore::workshop(const std::string& id, bool legacySkill) const
{
    return line((legacySkill ? "skills." : "upgrades.") + id);
}

std::string GrowthLore::buff(const std::string& id) const { return line("buff." + id); }
std::string GrowthLore::prayer() const { return line("oath.prayer"); }

std::string GrowthLore::tier(int tier) const
{
    return line("oath.tier." + std::to_string(tier == 0 ? 1 : tier));
}

std::string GrowthLore::part(int part) const
{
    if (part < 0 || part >= oath::PartCount) return {};
    return line(std::string("oath.part.") + oath::PART_KEYS[part]);
}

std::string GrowthLore::miracle(int branch, int node) const
{
    if (branch < 0 || branch >= oath::BRANCHES || node < 0 || node >= 4) return {};
    return line(std::string("oath.miracle.") + oath::BRANCH_KEYS[branch] + "." + std::to_string(node));
}

#include "Progression/PlayerSaveStore.h"

#include "axmol.h"
#include "Progression/SaturatingInt.h"
#include "Campaign/CampaignConfig.h"
#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

#include <algorithm>
#include <cstdlib>

#if AX_TARGET_PLATFORM == AX_PLATFORM_WASM
#    include <emscripten/emscripten.h>
#endif

namespace
{
constexpr int SAVE_VERSION = 7;
constexpr const char* KEY_SAVE_VERSION = "cg.save.version";
constexpr const char* KEY_COINS = "cg.save.coins";
constexpr const char* KEY_CRYSTALS = "cg.save.crystals";
constexpr const char* KEY_HIGHEST_CLEARED_STAGE = "cg.save.campaign.highestClearedStage";
constexpr const char* KEY_HIGHEST_REWARDED_STAGE = "cg.save.campaign.highestRewardedStage";
constexpr const char* KEY_WALL_KIT_STOCK = "cg.save.campaign.wallKitStock";
constexpr const char* KEY_MANA_CHARM_STOCK = "cg.save.campaign.manaCharmStock";
constexpr const char* KEY_CAMPAIGN_PROGRESS = "cg.save.campaign.progress";

std::string encodeCampaign(const CampaignProgressionState& state)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    writer.StartObject();
    writer.Key("cleared"); writer.StartArray();
    for (const auto& id : state.cleared) writer.String(id.c_str());
    writer.EndArray();
    writer.Key("rewarded"); writer.StartArray();
    for (const auto& id : state.rewarded) writer.String(id.c_str());
    writer.EndArray();
    writer.Key("personalBossWins"); writer.StartArray();
    for (const auto& id : state.personalBossWins) writer.String(id.c_str());
    writer.EndArray();
    writer.Key("currentLevelId"); writer.String(state.currentLevelId.c_str());
    writer.EndObject();
    return buffer.GetString();
}

CampaignProgressionState decodeCampaign(const std::string& text)
{
    rapidjson::Document doc;
    doc.Parse(text.c_str());
    CampaignProgressionState state;
    if (doc.HasParseError() || !doc.IsObject()) return state;
    const auto readIds = [&doc](const char* key, std::set<std::string>& ids) {
        if (!doc.HasMember(key) || !doc[key].IsArray()) return;
        for (const auto& id : doc[key].GetArray())
            if (id.IsString() && validCampaignId(id.GetString())) ids.insert(id.GetString());
    };
    readIds("cleared", state.cleared);
    readIds("rewarded", state.rewarded);
    // 旧档可能由自动机通关。只信亲征胜利记录，缺失时保留进度并在下次遇到时求援。
    readIds("personalBossWins", state.personalBossWins);
    if (doc.HasMember("currentLevelId") && doc["currentLevelId"].IsString())
        state.currentLevelId = doc["currentLevelId"].GetString();
    return state;
}

std::string upgradeStorageKey(const std::string& key)
{
    return "cg.save.upgrade." + key;
}

std::string skillStorageKey(const std::string& key)
{
    return "cg.save.skill." + key;
}

class PlatformStorage final : public PlayerSaveStorage
{
public:
    int read(const char* key, int fallback) const override
    {
#if AX_TARGET_PLATFORM == AX_PLATFORM_WASM
        return EM_ASM_INT({
            const key = UTF8ToString($0);
            const fallback = $1;
            try {
                let value = null;
                if (typeof wx !== 'undefined' && typeof wx.getStorageSync === 'function') {
                    value = wx.getStorageSync(key);
                } else if (typeof localStorage !== 'undefined') {
                    value = localStorage.getItem(key);
                }
                if (value === null || value === undefined || String(value).length === 0) return fallback;
                const parsed = parseInt(value, 10);
                return isNaN(parsed) ? fallback : parsed;
            } catch (e) {
                console.warn('[Progression][Save] read storage failed: ' + key, e);
                return fallback;
            }
        }, key, fallback);
#else
        return ax::UserDefault::getInstance()->getIntegerForKey(key, fallback);
#endif
    }

    void write(const char* key, int value) override
    {
#if AX_TARGET_PLATFORM == AX_PLATFORM_WASM
        EM_ASM({
            const key = UTF8ToString($0);
            const value = $1;
            try {
                if (typeof wx !== 'undefined' && typeof wx.setStorageSync === 'function') {
                    wx.setStorageSync(key, value);
                } else if (typeof localStorage !== 'undefined') {
                    localStorage.setItem(key, String(value));
                }
            } catch (e) {
                console.warn('[Progression][Save] write storage failed: ' + key, e);
            }
        }, key, value);
#else
        ax::UserDefault::getInstance()->setIntegerForKey(key, value);
#endif
    }

    std::string readText(const char* key) const override
    {
#if AX_TARGET_PLATFORM == AX_PLATFORM_WASM
        auto* value = reinterpret_cast<char*>(EM_ASM_PTR({
            const key = UTF8ToString($0);
            try {
                const value = typeof wx !== 'undefined' && typeof wx.getStorageSync === 'function'
                    ? wx.getStorageSync(key) : (typeof localStorage !== 'undefined' ? localStorage.getItem(key) : null);
                if (value === null || value === undefined) return 0;
                const text = String(value);
                const size = lengthBytesUTF8(text) + 1;
                const ptr = _malloc(size);
                if (ptr) stringToUTF8(text, ptr, size);
                return ptr;
            } catch (e) {
                console.warn('[Campaign][Save] read storage failed: ' + key, e);
                return 0;
            }
        }, key));
        std::string result = value ? value : "";
        std::free(value);
        return result;
#else
        return std::string(ax::UserDefault::getInstance()->getStringForKey(key, ""));
#endif
    }

    void writeText(const char* key, const std::string& value) override
    {
#if AX_TARGET_PLATFORM == AX_PLATFORM_WASM
        EM_ASM({
            const key = UTF8ToString($0);
            const value = UTF8ToString($1);
            try {
                if (typeof wx !== 'undefined' && typeof wx.setStorageSync === 'function') wx.setStorageSync(key, value);
                else if (typeof localStorage !== 'undefined') localStorage.setItem(key, value);
            } catch (e) {
                console.warn('[Campaign][Save] write storage failed: ' + key, e);
            }
        }, key, value.c_str());
#else
        ax::UserDefault::getInstance()->setStringForKey(key, value);
#endif
    }

    void flush() override
    {
#if AX_TARGET_PLATFORM != AX_PLATFORM_WASM
        ax::UserDefault::getInstance()->flush();
#endif
    }
};
}  // namespace

PlayerSaveStorage& platformPlayerSaveStorage()
{
    static PlatformStorage storage;
    return storage;
}

PlayerSaveSnapshot PlayerSaveStore::load(
    const std::vector<UpgradeDefinition>& upgrades,
    const std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)>& skills,
    int legacyStageCount) const
{
    PlayerSaveSnapshot snapshot;
    snapshot.version = _storage.read(KEY_SAVE_VERSION, 0);
    if (snapshot.version >= 7) snapshot.oath = _storage.readText("cg.save.oath");
    const int version = snapshot.version;
    snapshot.coins = version >= 1 ? _storage.read(KEY_COINS, 0) : 0;
    snapshot.crystals = version >= 1 ? _storage.read(KEY_CRYSTALS, 0) : 0;
    snapshot.highestClearedStage = version >= 3 ? _storage.read(KEY_HIGHEST_CLEARED_STAGE, 0) : 0;
    // v4 之前通关的玩家已经拿过旧版固定奖励，迁移时不补发三选一。
    snapshot.highestRewardedStage = version >= 4 ? _storage.read(KEY_HIGHEST_REWARDED_STAGE, 0)
                                                 : snapshot.highestClearedStage;
    snapshot.campaign = version >= 7 ? decodeCampaign(_storage.readText(KEY_CAMPAIGN_PROGRESS))
        : CampaignProgressionModel::migrateLegacy(snapshot.highestClearedStage, snapshot.highestRewardedStage,
                                                  legacyStageCount);
    snapshot.wallKitStock = version >= 5 ? std::max(0, _storage.read(KEY_WALL_KIT_STOCK, 0)) : 0;
    snapshot.manaCharmStock = version >= 5 ? std::max(0, _storage.read(KEY_MANA_CHARM_STOCK, 0)) : 0;
    snapshot.experience = version >= 6 ? std::max(0, _storage.read("cg.save.experience", 0)) : 0;
    for (int slot = 0; slot < ResearchSpellLoadout::COUNT; ++slot)
    {
        const auto key = "cg.save.research.slot." + std::to_string(slot);
        snapshot.researchLoadout[slot] = version >= 6 ? static_cast<ResearchSpellId>(_storage.read(key.c_str(), -1)) : ResearchSpellId::None;
    }
    snapshot.upgradeLevels.reserve(upgrades.size());
    for (const auto& definition : upgrades)
    {
        const auto key = upgradeStorageKey(definition.key);
        int stored = version >= 2 ? _storage.read(key.c_str(), definition.initialLevel) : definition.initialLevel;
        // Legacy one-time spell ownership becomes level one without charging again.
        if (version >= 2 && version < 6 && definition.spell.present())
        {
            const char* legacy = definition.spell.id == ResearchSpellId::Fireball ? "fireball" :
                definition.spell.id == ResearchSpellId::GlacialSpike ? "freeze" :
                definition.spell.id == ResearchSpellId::LightningStrike ? "lightning" : nullptr;
            if (legacy && _storage.read(skillStorageKey(legacy).c_str(), 0)) stored = std::max(1, stored);
        }
        snapshot.upgradeLevels.push_back(definition.clampLevel(stored));
    }
    // Removed project-only nodes are refunded once when the original tree is installed.
    // Their storage keys remain intact as migration evidence and are never treated as active upgrades.
    if (version >= 2 && version < 6 && std::any_of(upgrades.begin(), upgrades.end(), [](const auto& node) { return node.spell.present(); }))
    {
        const std::pair<const char*, std::vector<int>> coins[]{{"wall_armor", {20,45,80}},
            {"spell_efficiency", {18,42,80}}, {"thorn_armor", {10,20}}};
        for (const auto& [id, prices] : coins)
        {
            const int level = std::clamp(_storage.read(upgradeStorageKey(id).c_str(), 0), 0, static_cast<int>(prices.size()));
            for (int i = 0; i < level; ++i) snapshot.coins = addClamped(snapshot.coins, prices[i]);
        }
        if (_storage.read("cg.save.upgrade.mana_flow", 0) > 0) snapshot.crystals = addClamped(snapshot.crystals, 3);
    }
    for (const auto& definition : skills)
    {
        const auto key = skillStorageKey(definition.key);
        snapshot.skillUnlocked[static_cast<size_t>(definition.id)] =
            version >= 2 ? _storage.read(key.c_str(), definition.defaultUnlocked ? 1 : 0) != 0
                         : definition.defaultUnlocked;
    }
    return snapshot;
}

void PlayerSaveStore::save(
    const PlayerSaveSnapshot& snapshot, const std::vector<UpgradeDefinition>& upgrades,
    const std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)>& skills)
{
    _storage.writeText("cg.save.oath", snapshot.oath);
    _storage.writeText(KEY_CAMPAIGN_PROGRESS, encodeCampaign(snapshot.campaign));
    _storage.write("cg.save.experience", snapshot.experience);
    for (int slot = 0; slot < ResearchSpellLoadout::COUNT; ++slot)
    {
        const auto key = "cg.save.research.slot." + std::to_string(slot);
        _storage.write(key.c_str(), static_cast<int>(snapshot.researchLoadout[slot]));
    }
    _storage.write(KEY_COINS, snapshot.coins);
    _storage.write(KEY_CRYSTALS, snapshot.crystals);
    _storage.write(KEY_HIGHEST_CLEARED_STAGE, snapshot.highestClearedStage);
    _storage.write(KEY_HIGHEST_REWARDED_STAGE, snapshot.highestRewardedStage);
    _storage.write(KEY_WALL_KIT_STOCK, snapshot.wallKitStock);
    _storage.write(KEY_MANA_CHARM_STOCK, snapshot.manaCharmStock);
    for (size_t i = 0; i < upgrades.size(); ++i)
    {
        const auto key = upgradeStorageKey(upgrades[i].key);
        _storage.write(key.c_str(), i < snapshot.upgradeLevels.size() ? snapshot.upgradeLevels[i] : 0);
    }
    for (const auto& definition : skills)
    {
        const auto key = skillStorageKey(definition.key);
        _storage.write(key.c_str(), snapshot.skillUnlocked[static_cast<size_t>(definition.id)] ? 1 : 0);
    }
    _storage.write(KEY_SAVE_VERSION, SAVE_VERSION);
    _storage.flush();
}

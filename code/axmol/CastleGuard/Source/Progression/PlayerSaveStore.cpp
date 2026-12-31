#include "Progression/PlayerSaveStore.h"

#include "axmol.h"
#include "Progression/SaturatingInt.h"
#include "Campaign/CampaignConfig.h"
#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <map>
#include <string_view>

#if AX_TARGET_PLATFORM == AX_PLATFORM_WASM
#    include <emscripten/emscripten.h>
#endif

namespace
{
constexpr int SAVE_VERSION = 8;
// 上一版（只有闯关进度、没有图鉴）暂存的预写记录仍可恢复，恢复后按旧档回填图鉴。
constexpr int PREVIOUS_SAVE_VERSION = 7;
constexpr const char* KEY_PENDING = "cg.save.pending";
constexpr const char* KEY_OATH = "cg.save.oath";
constexpr const char* KEY_EXPERIENCE = "cg.save.experience";
constexpr const char* KEY_SAVE_VERSION = "cg.save.version";
constexpr const char* KEY_COINS = "cg.save.coins";
constexpr const char* KEY_CRYSTALS = "cg.save.crystals";
constexpr const char* KEY_HIGHEST_CLEARED_STAGE = "cg.save.campaign.highestClearedStage";
constexpr const char* KEY_HIGHEST_REWARDED_STAGE = "cg.save.campaign.highestRewardedStage";
constexpr const char* KEY_WALL_KIT_STOCK = "cg.save.campaign.wallKitStock";
constexpr const char* KEY_MANA_CHARM_STOCK = "cg.save.campaign.manaCharmStock";
constexpr const char* KEY_CAMPAIGN_PROGRESS = "cg.save.campaign.progress";
constexpr const char* KEY_CODEX = "cg.save.codex";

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
    writer.Key("stars"); writer.StartObject();
    for (const auto& [id, record] : state.stars)
    {
        writer.Key(id.c_str());
        writer.StartObject();
        writer.Key("m"); writer.Int(record.mask);
        writer.Key("w"); writer.Int(record.bestWall);
        writer.EndObject();
    }
    writer.EndObject();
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
    // 星记录是后加的字段：旧档没有它，坏条目跳过，不影响进度。
    if (doc.HasMember("stars") && doc["stars"].IsObject())
    {
        for (auto it = doc["stars"].MemberBegin(); it != doc["stars"].MemberEnd(); ++it)
        {
            const auto& entry = it->value;
            if (!validCampaignId(it->name.GetString()) || !entry.IsObject() || !entry.HasMember("m") ||
                !entry["m"].IsInt() || !entry.HasMember("w") || !entry["w"].IsInt())
                continue;
            StarRecord record;
            record.mask = entry["m"].GetInt() & ((1 << STAR_COUNT) - 1);
            record.bestWall = std::clamp(entry["w"].GetInt(), 0, 100);
            if (record.mask != 0 || record.bestWall != 0) state.stars[it->name.GetString()] = record;
        }
    }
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

std::string spellSlotKey(int slot)
{
    return "cg.save.research.slot." + std::to_string(slot);
}

// 检查存储损坏，包括仍能解析的金额或节点改动。正常 v7 存档无需校验码。
std::string batchChecksum(std::string_view body)
{
    uint32_t hash = 2166136261u;
    for (const unsigned char byte : body) hash = (hash ^ byte) * 16777619u;
    return std::to_string(hash);
}

// 单键先存整批绝对值。恢复时只重写这一批，不执行击杀、战斗结算或奖励领取。
struct SaveBatch
{
    std::string oath, campaign, codex;
    std::map<std::string, int> values;

    std::string encode() const;
    bool decode(const std::string& record);
    void publish(PlayerSaveStorage& storage) const;
};

std::string SaveBatch::encode() const
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    writer.StartObject();
    writer.Key(KEY_OATH); writer.String(oath.c_str());
    writer.Key(KEY_CAMPAIGN_PROGRESS); writer.String(campaign.c_str());
    writer.Key(KEY_CODEX); writer.String(codex.c_str());
    for (const auto& [key, value] : values)
    {
        writer.Key(key.c_str());
        writer.Int(value);
    }
    writer.EndObject();
    const std::string body(buffer.GetString(), buffer.GetSize());
    return batchChecksum(body) + '\n' + body;
}

bool SaveBatch::decode(const std::string& record)
{
    const auto split = record.find('\n');
    if (split == std::string::npos || split > 10) return false;
    const auto body = std::string_view(record).substr(split + 1);
    if (record.substr(0, split) != batchChecksum(body)) return false;
    rapidjson::Document doc;
    doc.Parse(body.data(), body.size());
    if (!doc.IsObject() || !doc.HasMember(KEY_OATH) || !doc[KEY_OATH].IsString() ||
        !doc.HasMember(KEY_CAMPAIGN_PROGRESS) || !doc[KEY_CAMPAIGN_PROGRESS].IsString()) return false;
    oath = doc[KEY_OATH].GetString();
    campaign = doc[KEY_CAMPAIGN_PROGRESS].GetString();
    // 上一版的记录没有图鉴，读出为空；有就必须是对象。
    const bool hasCodex = doc.HasMember(KEY_CODEX);
    if (hasCodex)
    {
        if (!doc[KEY_CODEX].IsString()) return false;
        codex = doc[KEY_CODEX].GetString();
        rapidjson::Document progress;
        progress.Parse(codex.c_str());
        if (progress.HasParseError() || !progress.IsObject()) return false;
    }
    rapidjson::Document progress;
    progress.Parse(campaign.c_str());
    if (!progress.IsObject() || !progress.HasMember("cleared") || !progress["cleared"].IsArray() ||
        !progress.HasMember("rewarded") || !progress["rewarded"].IsArray() ||
        !progress.HasMember("currentLevelId") || !progress["currentLevelId"].IsString()) return false;
    if (!oath.empty())
    {
        rapidjson::Document tower;
        tower.Parse(oath.c_str());
        if (!tower.IsObject() || !tower.HasMember("v") || !tower["v"].IsUint() ||
            !tower.HasMember("player") || !tower["player"].IsUint()) return false;
    }

    // 恢复记录不可指定任意存储键。固定项必须齐全，技能和升级沿用保存时的稳定 ID。
    for (const auto key : {KEY_SAVE_VERSION, KEY_COINS, KEY_CRYSTALS, KEY_EXPERIENCE,
                           KEY_HIGHEST_CLEARED_STAGE, KEY_HIGHEST_REWARDED_STAGE, KEY_WALL_KIT_STOCK, KEY_MANA_CHARM_STOCK})
    {
        if (!doc.HasMember(key) || !doc[key].IsInt() || doc[key].GetInt() < 0) return false;
        values[key] = doc[key].GetInt();
    }
    const int version = values.at(KEY_SAVE_VERSION);
    if (version != SAVE_VERSION && !(version == PREVIOUS_SAVE_VERSION && !hasCodex)) return false;
    if (version == SAVE_VERSION && !hasCodex) return false;
    for (int slot = 0; slot < ResearchSpellLoadout::COUNT; ++slot)
    {
        const auto key = spellSlotKey(slot);
        if (!doc.HasMember(key.c_str()) || !doc[key.c_str()].IsInt()) return false;
        const int id = doc[key.c_str()].GetInt();
        if (id < int(ResearchSpellId::None) || id >= int(ResearchSpellId::Count)) return false;
        values[key] = id;
    }
    for (const auto& field : doc.GetObject())
    {
        const std::string key(field.name.GetString(), field.name.GetStringLength());
        if (key == KEY_OATH || key == KEY_CAMPAIGN_PROGRESS || key == KEY_CODEX || values.count(key)) continue;
        const bool skill = key.rfind("cg.save.skill.", 0) == 0;
        if ((!skill && key.rfind("cg.save.upgrade.", 0) != 0) ||
            !validCampaignId(key.substr(skill ? sizeof("cg.save.skill.") - 1 : sizeof("cg.save.upgrade.") - 1)) ||
            !field.value.IsInt() ||
            field.value.GetInt() < 0 || (skill && field.value.GetInt() > 1)) return false;
        values[key] = field.value.GetInt();
    }
    return doc.MemberCount() == values.size() + (hasCodex ? 3 : 2);
}

void SaveBatch::publish(PlayerSaveStorage& storage) const
{
    storage.writeText(KEY_OATH, oath);
    storage.writeText(KEY_CAMPAIGN_PROGRESS, campaign);
    storage.writeText(KEY_CODEX, codex);
    for (const auto& [key, value] : values) storage.write(key.c_str(), value);
    storage.flush();
    // 微信和浏览器逐键提交，中途失败时仍以预写批次为准。下次读档可再次尝试。
    if (storage.readText(KEY_OATH) != oath || storage.readText(KEY_CAMPAIGN_PROGRESS) != campaign ||
        storage.readText(KEY_CODEX) != codex ||
        !std::all_of(values.begin(), values.end(), [&](const auto& item) {
            return storage.read(item.first.c_str(), std::numeric_limits<int>::min()) == item.second;
        }))
    {
        AXLOGW("[Progression][Save] incomplete save, keeping pending snapshot");
        return;
    }
    storage.writeText(KEY_PENDING, "");
    storage.flush();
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
                console.warn('[Progression][Save] read storage failed: ' + key, e);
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
                console.warn('[Progression][Save] write storage failed: ' + key, e);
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
    const auto record = _storage.readText(KEY_PENDING);
    SaveBatch batch;
    const bool recovered = !record.empty() && batch.decode(record);
    if (recovered) batch.publish(_storage);
    else if (!record.empty()) AXLOGW("[Progression][Save] invalid pending snapshot ignored");
    const auto read = [&](const char* key, int fallback) {
        if (recovered)
        {
            const auto it = batch.values.find(key);
            if (it != batch.values.end()) return it->second;
        }
        return _storage.read(key, fallback);
    };
    PlayerSaveSnapshot snapshot;
    snapshot.version = read(KEY_SAVE_VERSION, 0);
    if (snapshot.version >= 7) snapshot.oath = recovered ? batch.oath : _storage.readText(KEY_OATH);
    if (snapshot.version >= 8) snapshot.codex = CollectionModel::decode(recovered ? batch.codex : _storage.readText(KEY_CODEX));
    const int version = snapshot.version;
    snapshot.coins = version >= 1 ? read(KEY_COINS, 0) : 0;
    snapshot.crystals = version >= 1 ? read(KEY_CRYSTALS, 0) : 0;
    snapshot.highestClearedStage = version >= 3 ? read(KEY_HIGHEST_CLEARED_STAGE, 0) : 0;
    // v4 之前通关的玩家已经拿过旧版固定奖励，迁移时不补发三选一。
    snapshot.highestRewardedStage = version >= 4 ? read(KEY_HIGHEST_REWARDED_STAGE, 0)
                                                 : snapshot.highestClearedStage;
    snapshot.campaign = version >= 7 ? decodeCampaign(recovered ? batch.campaign : _storage.readText(KEY_CAMPAIGN_PROGRESS))
        : CampaignProgressionModel::migrateLegacy(snapshot.highestClearedStage, snapshot.highestRewardedStage,
                                                  legacyStageCount);
    snapshot.wallKitStock = version >= 5 ? std::max(0, read(KEY_WALL_KIT_STOCK, 0)) : 0;
    snapshot.manaCharmStock = version >= 5 ? std::max(0, read(KEY_MANA_CHARM_STOCK, 0)) : 0;
    snapshot.experience = version >= 6 ? std::max(0, read(KEY_EXPERIENCE, 0)) : 0;
    for (int slot = 0; slot < ResearchSpellLoadout::COUNT; ++slot)
    {
        const auto key = spellSlotKey(slot);
        snapshot.researchLoadout[slot] = version >= 6 ? static_cast<ResearchSpellId>(read(key.c_str(), -1)) : ResearchSpellId::None;
    }
    snapshot.upgradeLevels.reserve(upgrades.size());
    for (const auto& definition : upgrades)
    {
        const auto key = upgradeStorageKey(definition.key);
        int stored = version >= 2 ? read(key.c_str(), definition.initialLevel) : definition.initialLevel;
        // Legacy one-time spell ownership becomes level one without charging again.
        if (version >= 2 && version < 6 && definition.spell.present())
        {
            const char* legacy = definition.spell.id == ResearchSpellId::Fireball ? "fireball" :
                definition.spell.id == ResearchSpellId::GlacialSpike ? "freeze" :
                definition.spell.id == ResearchSpellId::LightningStrike ? "lightning" : nullptr;
            if (legacy && read(skillStorageKey(legacy).c_str(), 0)) stored = std::max(1, stored);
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
            const int level = std::clamp(read(upgradeStorageKey(id).c_str(), 0), 0, static_cast<int>(prices.size()));
            for (int i = 0; i < level; ++i) snapshot.coins = addClamped(snapshot.coins, prices[i]);
        }
        if (read("cg.save.upgrade.mana_flow", 0) > 0) snapshot.crystals = addClamped(snapshot.crystals, 3);
    }
    for (const auto& definition : skills)
    {
        const auto key = skillStorageKey(definition.key);
        snapshot.skillUnlocked[static_cast<size_t>(definition.id)] =
            version >= 2 ? read(key.c_str(), definition.defaultUnlocked ? 1 : 0) != 0
                         : definition.defaultUnlocked;
    }
    return snapshot;
}

bool PlayerSaveStore::save(
    const PlayerSaveSnapshot& snapshot, const std::vector<UpgradeDefinition>& upgrades,
    const std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)>& skills)
{
    SaveBatch batch;
    batch.oath = snapshot.oath;
    batch.campaign = encodeCampaign(snapshot.campaign);
    batch.codex = CollectionModel::encode(snapshot.codex);
    batch.values = {{KEY_SAVE_VERSION, SAVE_VERSION}, {KEY_COINS, snapshot.coins}, {KEY_CRYSTALS, snapshot.crystals},
                    {KEY_EXPERIENCE, snapshot.experience}, {KEY_HIGHEST_CLEARED_STAGE, snapshot.highestClearedStage},
                    {KEY_HIGHEST_REWARDED_STAGE, snapshot.highestRewardedStage}, {KEY_WALL_KIT_STOCK, snapshot.wallKitStock},
                    {KEY_MANA_CHARM_STOCK, snapshot.manaCharmStock}};
    for (int slot = 0; slot < ResearchSpellLoadout::COUNT; ++slot)
        batch.values[spellSlotKey(slot)] = static_cast<int>(snapshot.researchLoadout[slot]);
    for (size_t i = 0; i < upgrades.size(); ++i)
        batch.values[upgradeStorageKey(upgrades[i].key)] = i < snapshot.upgradeLevels.size() ? snapshot.upgradeLevels[i] : 0;
    for (const auto& definition : skills)
        if (!definition.key.empty())
            batch.values[skillStorageKey(definition.key)] = snapshot.skillUnlocked[static_cast<size_t>(definition.id)] ? 1 : 0;

    const auto record = batch.encode();
    _storage.writeText(KEY_PENDING, record);
    _storage.flush();
    if (_storage.readText(KEY_PENDING) != record)
    {
        AXLOGW("[Progression][Save] cannot stage snapshot, leaving previous save intact");
        return false;
    }
    batch.publish(_storage);
    return true;
}

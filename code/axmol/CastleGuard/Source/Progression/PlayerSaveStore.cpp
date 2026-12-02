#include "Progression/PlayerSaveStore.h"

#include "axmol.h"

#include <algorithm>

#if AX_TARGET_PLATFORM == AX_PLATFORM_WASM
#    include <emscripten/emscripten.h>
#endif

namespace
{
constexpr int SAVE_VERSION = 5;
constexpr const char* KEY_SAVE_VERSION = "cg.save.version";
constexpr const char* KEY_COINS = "cg.save.coins";
constexpr const char* KEY_CRYSTALS = "cg.save.crystals";
constexpr const char* KEY_HIGHEST_CLEARED_STAGE = "cg.save.campaign.highestClearedStage";
constexpr const char* KEY_HIGHEST_REWARDED_STAGE = "cg.save.campaign.highestRewardedStage";
constexpr const char* KEY_WALL_KIT_STOCK = "cg.save.campaign.wallKitStock";
constexpr const char* KEY_MANA_CHARM_STOCK = "cg.save.campaign.manaCharmStock";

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
                console.warn('[Campaign] read storage failed: ' + key, e);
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
                console.warn('[Campaign] write storage failed: ' + key, e);
            }
        }, key, value);
#else
        ax::UserDefault::getInstance()->setIntegerForKey(key, value);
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
    const std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)>& skills) const
{
    PlayerSaveSnapshot snapshot;
    snapshot.version = _storage.read(KEY_SAVE_VERSION, 0);
    const int version = snapshot.version;
    snapshot.coins = version >= 1 ? _storage.read(KEY_COINS, 0) : 0;
    snapshot.crystals = version >= 1 ? _storage.read(KEY_CRYSTALS, 0) : 0;
    snapshot.highestClearedStage = version >= 3 ? _storage.read(KEY_HIGHEST_CLEARED_STAGE, 0) : 0;
    // v4 之前通关的玩家已经拿过旧版固定奖励，迁移时不补发三选一。
    snapshot.highestRewardedStage = version >= 4 ? _storage.read(KEY_HIGHEST_REWARDED_STAGE, 0)
                                                 : snapshot.highestClearedStage;
    snapshot.wallKitStock = version >= 5 ? std::max(0, _storage.read(KEY_WALL_KIT_STOCK, 0)) : 0;
    snapshot.manaCharmStock = version >= 5 ? std::max(0, _storage.read(KEY_MANA_CHARM_STOCK, 0)) : 0;
    snapshot.upgradeLevels.reserve(upgrades.size());
    for (const auto& definition : upgrades)
    {
        const auto key = upgradeStorageKey(definition.key);
        const int stored = version >= 2 ? _storage.read(key.c_str(), 0) : 0;
        snapshot.upgradeLevels.push_back(std::clamp(stored, 0, definition.maxLevel()));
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
    _storage.write(KEY_SAVE_VERSION, SAVE_VERSION);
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
    _storage.flush();
}

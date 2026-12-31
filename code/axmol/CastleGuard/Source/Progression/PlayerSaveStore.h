#pragma once

#include "Progression/ProgressionTypes.h"
#include "Campaign/CampaignProgressionModel.h"
#include "Campaign/CollectionModel.h"

struct PlayerSaveSnapshot
{
    int version = 0;
    std::string oath;  // Independently versioned optional extension to v7.
    int experience = 0;
    ResearchSpellLoadout::Slots researchLoadout{ResearchSpellId::None, ResearchSpellId::None, ResearchSpellId::None};
    int coins = 0;
    int crystals = 0;
    int highestClearedStage = 0;
    int highestRewardedStage = 0;
    CampaignProgressionState campaign;
    CodexProgress codex;  // v8 起保存。更早的存档读出为空，由 GameData 按已通关关卡回填。
    int wallKitStock = 0;
    int manaCharmStock = 0;
    std::vector<int> upgradeLevels;
    std::array<bool, static_cast<size_t>(SkillId::Count)> skillUnlocked{};
};

// 存档后端处理整数和字符串键值；格式和版本迁移由 PlayerSaveStore 负责。
class PlayerSaveStorage
{
public:
    virtual ~PlayerSaveStorage() = default;
    virtual int read(const char* key, int fallback) const = 0;
    virtual void write(const char* key, int value) = 0;
    virtual std::string readText(const char* key) const = 0;
    virtual void writeText(const char* key, const std::string& value) = 0;
    virtual void flush() = 0;
};

PlayerSaveStorage& platformPlayerSaveStorage();

class PlayerSaveStore
{
public:
    explicit PlayerSaveStore(PlayerSaveStorage& storage) : _storage(storage) {}

    PlayerSaveSnapshot load(const std::vector<UpgradeDefinition>& upgrades,
                            const std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)>& skills,
                            int legacyStageCount = 50) const;
    // 完整快照预写成功即能在下次读档时恢复。失败时不改旧档各项。
    bool save(const PlayerSaveSnapshot& snapshot, const std::vector<UpgradeDefinition>& upgrades,
              const std::array<SkillDefinition, static_cast<size_t>(SkillId::Count)>& skills);

private:
    PlayerSaveStorage& _storage;
};

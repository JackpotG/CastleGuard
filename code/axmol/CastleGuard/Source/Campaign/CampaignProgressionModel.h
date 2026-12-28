#pragma once

#include <set>
#include <string>
#include <vector>

enum class MonsterType;

struct CampaignProgressionState
{
    std::set<std::string> cleared;
    std::set<std::string> rewarded;
    std::string currentLevelId;
    std::set<std::string> personalBossWins;
};

// 进度以稳定 ID 持久化，关数只用于显示和顺序检查。
class CampaignProgressionModel
{
public:
    explicit CampaignProgressionModel(std::vector<std::string> levelIds = {},
                                      CampaignProgressionState state = {});

    static CampaignProgressionState migrateLegacy(int cleared, int rewarded, int legacyStageCount);

    const CampaignProgressionState& state() const { return _state; }
    int highestClearedStage() const;
    int highestRewardedStage() const;
    int pendingRewardStage() const;
    int nextStage() const;
    bool hasUnclearedStages() const;
    bool completeStage(int stage, bool offerFirstClearLoot = true);
    void recordBossVictory(MonsterType type);
    bool claimRewardStage(int stage);
    void setHighestClearedStage(int stage);
    void setHighestRewardedStage(int stage);

private:
    int consecutiveCount(const std::set<std::string>& ids) const;
    void refreshCurrentLevel();

    std::vector<std::string> _levelIds;
    CampaignProgressionState _state;
};

#pragma once

#include "Campaign/StarRating.h"

#include <map>
#include <set>
#include <string>
#include <vector>

struct CampaignProgressionState
{
    std::set<std::string> cleared;
    std::set<std::string> rewarded;
    std::string currentLevelId;
    // 仅保留旧档历史，亲征要求只读关卡配置。
    std::set<std::string> personalBossWins;
    // 每关拿到过的星和历史最好的城墙剩余。没有记录的已通关关卡视为只有第一颗星。
    std::map<std::string, StarRecord> stars;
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
    bool claimRewardStage(int stage);
    // 这一关已拿到的星：存档记录，加上已通关隐含的第一颗。
    int earnedStars(int stage) const;
    // 把一局判定的星并入这一关的记录（重打只补星），返回合并后的记录。stage 超出范围时不记录。
    StarRecord recordStars(int stage, int earned, int wall);
    void setHighestClearedStage(int stage);
    void setHighestRewardedStage(int stage);

private:
    int consecutiveCount(const std::set<std::string>& ids) const;
    void refreshCurrentLevel();

    std::vector<std::string> _levelIds;
    CampaignProgressionState _state;
};

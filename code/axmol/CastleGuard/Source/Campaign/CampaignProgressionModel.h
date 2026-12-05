#pragma once

// 纯关卡进度规则：只允许顺序通关，防止异常结算或调试跳关越级写坏存档。
class CampaignProgressionModel
{
public:
    explicit CampaignProgressionModel(int highestClearedStage = 0, int highestRewardedStage = 0);

    int highestClearedStage() const { return _highestClearedStage; }
    int highestRewardedStage() const { return _highestRewardedStage; }
    int pendingRewardStage() const;
    int nextStage(int stageCount) const;
    bool completeStage(int stage, int stageCount, bool offerFirstClearLoot = true);
    bool claimRewardStage(int stage);
    void setHighestClearedStage(int stage);
    void setHighestRewardedStage(int stage);

private:
    int _highestClearedStage = 0;
    int _highestRewardedStage = 0;
};

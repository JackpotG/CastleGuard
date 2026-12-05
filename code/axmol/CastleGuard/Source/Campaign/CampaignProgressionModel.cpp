#include "Progression/GameData.h"

#include <algorithm>

CampaignProgressionModel::CampaignProgressionModel(int highestClearedStage, int highestRewardedStage)
{
    setHighestClearedStage(highestClearedStage);
    setHighestRewardedStage(highestRewardedStage);
}

int CampaignProgressionModel::pendingRewardStage() const
{
    return _highestRewardedStage < _highestClearedStage ? _highestRewardedStage + 1 : 0;
}

int CampaignProgressionModel::nextStage(int stageCount) const
{
    if (stageCount <= 0)
    {
        return 1;
    }
    return std::clamp(_highestClearedStage + 1, 1, stageCount);
}

bool CampaignProgressionModel::completeStage(int stage, int stageCount, bool offerFirstClearLoot)
{
    if (stageCount <= 0 || stage < 1 || stage > stageCount || stage != _highestClearedStage + 1)
    {
        return false;
    }
    _highestClearedStage = stage;
    if (!offerFirstClearLoot)
        _highestRewardedStage = stage;
    return true;
}

bool CampaignProgressionModel::claimRewardStage(int stage)
{
    if (stage < 1 || stage > _highestClearedStage || stage != _highestRewardedStage + 1)
    {
        return false;
    }
    _highestRewardedStage = stage;
    return true;
}

void CampaignProgressionModel::setHighestClearedStage(int stage)
{
    _highestClearedStage = std::max(0, stage);
    _highestRewardedStage = std::min(_highestRewardedStage, _highestClearedStage);
}

void CampaignProgressionModel::setHighestRewardedStage(int stage)
{
    _highestRewardedStage = std::clamp(stage, 0, _highestClearedStage);
}

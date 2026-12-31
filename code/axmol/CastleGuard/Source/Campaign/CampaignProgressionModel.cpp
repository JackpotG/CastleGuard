#include "Campaign/CampaignProgressionModel.h"
#include "Campaign/CampaignConfig.h"

#include <algorithm>
#include <utility>

CampaignProgressionModel::CampaignProgressionModel(std::vector<std::string> levelIds, CampaignProgressionState state)
    : _levelIds(std::move(levelIds)), _state(std::move(state))
{
    // 历史中已删除的关卡也保留，重新加入时不会重复发首通奖励。
    for (auto it = _state.rewarded.begin(); it != _state.rewarded.end();)
    {
        if (!_state.cleared.count(*it)) it = _state.rewarded.erase(it);
        else ++it;
    }
    refreshCurrentLevel();
}

CampaignProgressionState CampaignProgressionModel::migrateLegacy(int cleared, int rewarded, int legacyStageCount)
{
    CampaignProgressionState state;
    cleared = std::clamp(cleared, 0, legacyStageCount);
    rewarded = std::clamp(rewarded, 0, cleared);
    for (int stage = 1; stage <= cleared; ++stage)
    {
        const auto id = legacyLevelId(stage);
        state.cleared.insert(id);
        if (stage <= rewarded) state.rewarded.insert(id);
    }
    if (legacyStageCount > 0) state.currentLevelId = legacyLevelId(std::min(cleared + 1, legacyStageCount));
    return state;
}

int CampaignProgressionModel::consecutiveCount(const std::set<std::string>& ids) const
{
    const auto firstMissing = std::find_if(_levelIds.begin(), _levelIds.end(),
        [&ids](const auto& id) { return !ids.count(id); });
    return static_cast<int>(firstMissing - _levelIds.begin());
}

int CampaignProgressionModel::highestClearedStage() const { return consecutiveCount(_state.cleared); }
int CampaignProgressionModel::highestRewardedStage() const { return consecutiveCount(_state.rewarded); }

int CampaignProgressionModel::pendingRewardStage() const
{
    for (size_t i = 0; i < _levelIds.size(); ++i)
    {
        const auto& id = _levelIds[i];
        if (_state.cleared.count(id) && !_state.rewarded.count(id)) return static_cast<int>(i + 1);
    }
    return 0;
}

int CampaignProgressionModel::nextStage() const
{
    if (_levelIds.empty()) return 1;
    return std::min(highestClearedStage() + 1, static_cast<int>(_levelIds.size()));
}

bool CampaignProgressionModel::hasUnclearedStages() const
{
    return highestClearedStage() < static_cast<int>(_levelIds.size());
}

void CampaignProgressionModel::refreshCurrentLevel()
{
    _state.currentLevelId = _levelIds.empty() ? std::string{} : _levelIds[nextStage() - 1];
}

bool CampaignProgressionModel::completeStage(int stage, bool offerFirstClearLoot)
{
    if (!hasUnclearedStages() || stage != nextStage()) return false;
    const auto& id = _levelIds[stage - 1];
    _state.cleared.insert(id);
    if (!offerFirstClearLoot) _state.rewarded.insert(id);
    refreshCurrentLevel();
    return true;
}

bool CampaignProgressionModel::claimRewardStage(int stage)
{
    if (stage < 1 || stage != pendingRewardStage()) return false;
    _state.rewarded.insert(_levelIds[stage - 1]);
    return true;
}

int CampaignProgressionModel::earnedStars(int stage) const
{
    if (stage < 1 || stage > static_cast<int>(_levelIds.size())) return 0;
    const auto& id = _levelIds[stage - 1];
    const auto record = _state.stars.find(id);
    const int recorded = record == _state.stars.end() ? 0 : record->second.mask;
    return recorded | (_state.cleared.count(id) ? 1 : 0);
}

StarRecord CampaignProgressionModel::recordStars(int stage, int earned, int wall)
{
    if (stage < 1 || stage > static_cast<int>(_levelIds.size())) return {};
    auto& record = _state.stars[_levelIds[stage - 1]];
    record = mergeStars(record, earned, wall);
    return record;
}

void CampaignProgressionModel::setHighestClearedStage(int stage)
{
    stage = std::clamp(stage, 0, static_cast<int>(_levelIds.size()));
    for (size_t i = 0; i < _levelIds.size(); ++i)
    {
        if (i < static_cast<size_t>(stage)) _state.cleared.insert(_levelIds[i]);
        else
        {
            _state.cleared.erase(_levelIds[i]);
            _state.rewarded.erase(_levelIds[i]);
            _state.stars.erase(_levelIds[i]);
        }
    }
    refreshCurrentLevel();
}

void CampaignProgressionModel::setHighestRewardedStage(int stage)
{
    stage = std::clamp(stage, 0, highestClearedStage());
    for (size_t i = 0; i < _levelIds.size(); ++i)
    {
        if (i < static_cast<size_t>(stage)) _state.rewarded.insert(_levelIds[i]);
        else _state.rewarded.erase(_levelIds[i]);
    }
}

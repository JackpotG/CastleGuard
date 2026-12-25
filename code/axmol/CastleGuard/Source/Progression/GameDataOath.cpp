#include "Progression/GameData.h"
#include "Campaign/CampaignCatalog.h"
#include "axmol.h"
#include <chrono>

void GameData::loadTower(const std::string& saved)
{
    _tower.restore(saved);
    if (!_tower.player)
        _tower.player = uint32_t(std::chrono::system_clock::now().time_since_epoch().count()) | 1U;
    oath::Rollout rollout;
    if (rollout.parse(ax::FileUtils::getInstance()->getStringFromFile("config/oath.json")))
        _tower.rules = rollout.resolve(_tower.player);
    else
        AXLOGW("[OathTower] invalid rollout, disabling autonomy and mortal casting");
    if (_tower.trip.active())
    {
        if (!_tower.rules.autonomy) _tower.stop(oath::Stop::Disabled, _economy);
        else if (_tower.trip.startMs <= 0) _tower.stop(oath::Stop::Manual, _economy);
        else if (!_tower.machine.tier || !expeditionStage()) _tower.stop(oath::Stop::Changed, _economy);
        else if (pendingCampaignRewardStage()) _tower.stop(oath::Stop::Reward, _economy);
    }
    AXLOGI("[OathTower] world={}, autonomy={}, casting={}, ritual={}, tier={}", int(_tower.rules.world),
           _tower.rules.autonomy, _tower.rules.casting, int(_tower.rules.ritual), _tower.machine.tier);
}

int GameData::expeditionStage() const
{
    if (!_tower.trip.active()) return 0;
    const auto& levels = CampaignCatalog::shared().campaign().levels();
    for (int i = 0; i < int(levels.size()); ++i)
        if (levels[i].id == _tower.trip.level)
        {
            if (_tower.trip.order == oath::Order::Repeat)
                return (hasClearedLevel(levels[i].id) || i + 1 == nextStage()) ? i + 1 : 0;
            return i + 1 == nextStage() && hasUnclearedStages() ? i + 1 : 0;
        }
    return 0;
}

bool GameData::towerAction(oath::Action action, int index)
{
    if (!_tower.act(action, index, _economy)) return false;
    save();
    AXLOGI("[OathTower] action={}, item={}, tier={}, faith={}", int(action), index, _tower.machine.tier, _tower.faith.points);
    return true;
}

bool GameData::dispatch(oath::Order order, int64_t now, int repeatStage)
{
    if (_economy.runActive() || pendingCampaignRewardStage() ||
        !_tower.start(order, CampaignCatalog::shared().campaign().levels(), nextStage(), _campaign.state(), now, repeatStage))
        return false;
    save();
    return true;
}

void GameData::delayExpedition(int64_t delay)
{
    if (!_tower.trip.startMs || delay <= 0) return;
    _tower.trip.startMs += delay;
    save();
}

void GameData::recall(oath::Stop reason)
{
    if (!_tower.trip.active()) return;
    _economy.discardRun(false);
    _tower.stop(reason, _economy);
    save();
}

void GameData::takeCommand(bool summon)
{
    if (!_tower.trip.active()) return;
    // Invalidate the replay cursor immediately, while preserving the collection rate for this battle.
    _tower.trip.startMs = 0;
    if (summon) _tower.deliver(_economy);
    save();
}

#include "Progression/GameData.h"
#include "Campaign/CampaignCatalog.h"
#include "axmol.h"
#include <chrono>

void GameData::loadTower(const std::string& saved)
{
    oath::Rollout rollout;
    auto* files = ax::FileUtils::getInstance();
    if (!rollout.parse(files->getStringFromFile("config/oath.json")))
        AXLOGW("[OathTower] invalid oath config, using safe defaults");
    else if (rollout.separateRelease && !rollout.parseRelease(files->getStringFromFile("config/release.json")))
        AXLOGW("[OathTower] invalid release config, disabling autonomy and mortal casting");
    const auto newPlayer = uint32_t(std::chrono::system_clock::now().time_since_epoch().count()) | 1U;
    _tower.restore(saved, rollout, newPlayer);
    using namespace std::chrono;
    _tower.reconcileTrip(_economy, CampaignCatalog::shared().campaign().levels(), _campaign,
                         duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count());
    AXLOGI("[OathTower] world={}, autonomy={}, casting={}, ritual={}, tier={}", int(_tower.rules.world),
           _tower.rules.autonomy, _tower.rules.casting, int(_tower.rules.ritual), _tower.machine.tier);
}

Attendance GameData::attendanceAt(int stage) const
{
    const auto& levels = CampaignCatalog::shared().campaign().levels();
    if (stage < 1 || stage > int(levels.size())) return Attendance::Free;
    return levels[stage - 1].presence;
}

int GameData::expeditionStage() const
{
    const auto& levels = CampaignCatalog::shared().campaign().levels();
    const auto check = _tower.checkTrip(levels, nextStage(), _campaign.state());
    return check.reason == oath::Stop::None ? check.stage : 0;
}

bool GameData::towerAction(oath::Action action, int index)
{
    if (!_tower.act(action, index, _economy, nextStage())) return false;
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

void GameData::suspendExpedition(int64_t now)
{
    if (_tower.trip.startMs <= 0 || _tower.journal.catchingUp()) return;
    _tower.trip.absentSince = now;
    save();
}

void GameData::beginOfflineReturn(int64_t now)
{
    _tower.beginReturn(now);
}

void GameData::finishOfflineReturn()
{
    if (!_tower.journal.catchingUp()) return;
    _tower.finishReturn(_economy, expeditionStage());
    save();
}

void GameData::acknowledgeOfflineReturn()
{
    if (!_tower.journal.pending()) return;
    _tower.journal.acknowledge();
    save();
}

void GameData::delayExpedition(int64_t delay)
{
    if (!_tower.trip.startMs || delay <= 0) return;
    _tower.trip.startMs += delay;
    if (_tower.trip.absentSince) _tower.trip.absentSince += delay;
    save();
}

int GameData::recall(oath::Stop reason)
{
    if (!_tower.trip.active()) return 0;
    _economy.discardRun(false);
    const int stage = expeditionStage();
    const int delivered = _tower.stop(reason, _economy, stage ? stage : nextStage());
    save();
    return delivered;
}

int GameData::recallCargo()
{
    const int delivered = _tower.recallCargo(_economy);
    if (delivered < 0) return delivered;
    save();
    AXLOGI("[OathTower] cargo delivered={} transit={} active={}", delivered, _tower.trip.transit, _tower.trip.active());
    return delivered;
}

void GameData::takeCommand()
{
    if (!_tower.trip.active()) return;
    // Invalidate the replay cursor immediately, while preserving the order for the battle report.
    _tower.trip.startMs = 0;
    save();
}

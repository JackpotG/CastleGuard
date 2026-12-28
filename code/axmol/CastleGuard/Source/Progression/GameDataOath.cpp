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
        auto reason = _tower.checkTrip(CampaignCatalog::shared().campaign().levels(), nextStage(), _campaign.state());
        if (_tower.trip.startMs <= 0) reason = oath::Stop::Manual;
        else if (pendingCampaignRewardStage()) reason = oath::Stop::Reward;
        if (reason != oath::Stop::None)
        {
            // 旧指令可能已经停在亲征关。原先的在途物资照常交付，只记本次实际入库。
            const int before = _economy.totalCoins();
            _tower.stop(reason, _economy);
            if (_economy.totalCoins() > before || reason == oath::Stop::Boss ||
                reason == oath::Stop::Tutorial || reason == oath::Stop::Story)
            {
                using namespace std::chrono;
                _tower.journal.begin(duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count());
                _tower.journal.record({0, reason, nextStage(), 0, _economy.totalCoins() - before});
                _tower.journal.finish();
            }
        }
    }
    AXLOGI("[OathTower] world={}, autonomy={}, casting={}, ritual={}, tier={}", int(_tower.rules.world),
           _tower.rules.autonomy, _tower.rules.casting, int(_tower.rules.ritual), _tower.machine.tier);
}

Attendance GameData::attendanceAt(int stage) const
{
    const auto& levels = CampaignCatalog::shared().campaign().levels();
    if (stage < 1 || stage > int(levels.size())) return Attendance::Free;
    const auto& level = levels[stage - 1];
    return level.requiredAttendance(_campaign.state().personalBossWins);
}

int GameData::expeditionStage() const
{
    const auto& levels = CampaignCatalog::shared().campaign().levels();
    if (_tower.checkTrip(levels, nextStage(), _campaign.state()) != oath::Stop::None) return 0;
    for (int i = 0; i < int(levels.size()); ++i)
        if (levels[i].id == _tower.trip.level) return i + 1;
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

void GameData::beginOfflineReturn(int64_t now)
{
    if (_tower.trip.startMs > 0 && now > _tower.trip.startMs) _tower.journal.begin(now);
}

void GameData::finishOfflineReturn()
{
    _tower.journal.finish();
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

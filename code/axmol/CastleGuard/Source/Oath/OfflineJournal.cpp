#include "Oath/OathProgress.h"
#include "Progression/SaturatingInt.h"
#include <algorithm>
#include <limits>

namespace oath
{
int Progress::offlineMinutes() const
{
    int minutes = rules.offlineMinutes;
    for (int node = 0; node < 4; ++node)
        if (faith.learned(Faith::ReturnBranch, node)) minutes += rules.returnNodeMinutes;
    return minutes;
}

void Progress::beginReturn(int64_t now)
{
    if (!trip.active() || trip.startMs <= 0 || now <= trip.startMs) return;
    if (trip.absentSince <= 0 || trip.absentSince > now) trip.absentSince = trip.startMs;
    const int64_t budget = int64_t(offlineMinutes()) * 60000;
    const auto start = std::min(trip.absentSince, std::numeric_limits<int64_t>::max() - budget);
    journal.begin(now, start + budget);
}

void Progress::finishReturn(EconomyModel& wallet, int stage)
{
    if (!journal.catchingUp()) return;
    if (trip.active() && journal.capped())
    {
        // 截止时刻的半场没有结算资格。只有之前各场已搜集的在途物资进城。
        wallet.discardRun(false);
        const int delivered = stop(Stop::Vigil, wallet, stage);
        journal.record({0, Stop::Vigil, stage, 0, delivered});
    }
    else if (trip.active()) trip.absentSince = journal.until();
    journal.finish();
}

void OfflineJournal::record(const OfflineReceipt& stage)
{
    if (!catchingUp()) return;
    // 每关落盘。补算中断后继续合并尚未读过的同一份战报，绝不重复结算。
    if (!pending())
    {
        _entries.insert(_entries.begin(), OfflineReceipt{});
        if (_entries.size() > capacity) _entries.pop_back();
        _pending = true;
    }
    auto& r = _entries.front();
    r.returnedAt = _returnedAt;
    r.stop = stage.stop;
    r.stage = stage.stage;
    r.transit = stage.transit;
    r.wins = addClamped(r.wins, stage.wins);
    r.delivered = addClamped(r.delivered, stage.delivered);
    r.raided = addClamped(r.raided, stage.raided);
    r.costs = addClamped(r.costs, stage.costs);
    r.lost = addClamped(r.lost, stage.lost);
    r.crystals = addClamped(r.crystals, stage.crystals);
    r.experience = addClamped(r.experience, stage.experience);
    r.faith = addClamped(r.faith, stage.faith);
}

bool OfflineJournal::correctPendingStage(Stop reason, int previous, int waiting)
{
    if (!pending()) return false;
    auto& receipt = _entries.front();
    if (receipt.stop != reason || receipt.stage != previous) return false;
    receipt.stage = waiting;
    return true;
}

void OfflineJournal::restore(std::vector<OfflineReceipt> entries, bool pending)
{
    finish();
    if (entries.size() > capacity) entries.resize(capacity);
    _entries = std::move(entries);
    _pending = pending && !_entries.empty();
}
}

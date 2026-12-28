#include "Oath/OathProgress.h"
#include "Progression/SaturatingInt.h"

namespace oath
{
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
    r.returnedAt = _until;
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

void OfflineJournal::restore(std::vector<OfflineReceipt> entries, bool pending)
{
    _until = 0;
    if (entries.size() > capacity) entries.resize(capacity);
    _entries = std::move(entries);
    _pending = pending && !_entries.empty();
}
}

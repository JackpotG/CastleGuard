#include "Oath/WatchHistory.h"
#include "Battle/MonsterGuard.h"
#include <utility>

namespace oath
{
void WatchStats::sealImpact(SealEvent event)
{
    switch (event)
    {
    case SealEvent::None: break;
    case SealEvent::BlockedArrow: ++blockedArrows; break;
    case SealEvent::PlayerSpell: ++playerSpells; break;
    case SealEvent::MachineSpell: ++machineSpells; break;
    case SealEvent::Tower: ++tower; break;
    case SealEvent::Miracle: ++miracle; break;
    }
}

void WatchHistory::record(WatchEntry entry)
{
    if (_entries.size() == capacity) _entries.pop_back();
    _entries.insert(_entries.begin(), std::move(entry));
}

const WatchEntry* WatchHistory::previous(size_t index) const
{
    if (index >= _entries.size()) return nullptr;
    for (size_t i = index + 1; i < _entries.size(); ++i)
        if (_entries[i].level == _entries[index].level) return &_entries[i];
    return nullptr;
}
}

#pragma once

#include "Oath/OathRules.h"
#include "Oath/BossEncounter.h"
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

enum class SealEvent;

namespace oath
{
// 每场从出手和实际命中分别计数。命中沿用战报口径，只统计对本体造成伤害的箭。
struct ArcheryCount
{
    int shots = 0, hits = 0;
};

struct WatchStats
{
    ArcheryCount player, machine;
    int runners = 0, reached = 0;
    // 快速怪与其他怪都可瞄准时，自动机放箭的轮数及其中瞄向快速怪的轮数。
    int mixedVolleys = 0, atRunners = 0;
    int seals = 0, blockedArrows = 0;
    int playerSpells = 0, machineSpells = 0, tower = 0, miracle = 0;
    std::optional<BossRecord> boss;
    int broken() const { return playerSpells + machineSpells + tower + miracle; }
    void sealImpact(SealEvent event);
};

enum class Control { Divine, Automatic, Shared, Rescue };

// 记录参战时的设施和机件状态，不把城破后的损伤倒算进这一战。
struct WatchSetup
{
    int towers = 0, winchEfficiency = 0;
};

struct WatchEntry
{
    std::string level;
    int stage = 0, wave = 0, wall = 0;
    bool victory = false;
    Control control = Control::Divine;
    int tier = 0;
    Policy policy = Policy::Wall;
    Order route = Order::Rest;
    WatchStats stats;
    std::optional<WatchSetup> setup;
};

// 单关实战与出征的累计收支分开。只记已经结算的战斗，用稳定关卡 ID 找上一次。
class WatchHistory
{
public:
    static constexpr size_t capacity = 10;
    void record(WatchEntry entry);
    const std::vector<WatchEntry>& entries() const { return _entries; }
    const WatchEntry* previous(size_t index) const;

private:
    std::vector<WatchEntry> _entries;
};
}

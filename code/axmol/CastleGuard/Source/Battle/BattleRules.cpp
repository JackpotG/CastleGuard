#include "Battle/BattleRules.h"

FlankSide flankSide(int ordinal, int every)
{
    if (every < 1 || ordinal < 0 || ordinal % every != every - 1) return FlankSide::None;
    return (ordinal / every) % 2 == 0 ? FlankSide::Left : FlankSide::Right;
}

EliteAffix reinforcementAffix(std::size_t waveIndex, int slot)
{
    constexpr EliteAffix ORDER[] = {EliteAffix::Giant, EliteAffix::Swift, EliteAffix::Regen, EliteAffix::Command};
    constexpr std::size_t COUNT = sizeof(ORDER) / sizeof(ORDER[0]);
    return ORDER[(waveIndex + static_cast<std::size_t>(slot < 0 ? 0 : slot)) % COUNT];
}

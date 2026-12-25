#pragma once
#include "Oath/OathCosts.h"
#include <array>
#include <string>
#include <cstdint>

namespace oath
{
enum class World { Symbiosis, Independent, Branch };
enum class Ritual { Channel, Sacrifice, Either };
struct Rules
{
    Costs costs;
    World world = World::Symbiosis;
    Ritual ritual = Ritual::Channel;
    bool autonomy = false, casting = false;
    int advancePercent = 85, repeatPercent = 65, deliveryInterval = 5;
    int protectedCoins = 300, raidCap = 80, offlineMinutes = 30;
};
struct Rollout
{
    std::array<int, 3> worlds{}, rituals{};
    int autonomy = 0, casting = 0;
    Rules economy;
    bool parse(const std::string& json);
    Rules resolve(uint32_t player) const;
};
}

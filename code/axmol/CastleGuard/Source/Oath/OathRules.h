#pragma once
#include "Oath/TowerTree.h"
#include "Oath/OathTuning.h"
#include <array>
#include <string>
#include <cstdint>

namespace oath
{
enum class Order { Rest, Advance, Repeat };
enum class Policy { Wall, Fast, Ranged, Healer, Weak, Bomber, AvoidShield, Crowd, Count };
enum class World { Symbiosis, Independent, Branch };
enum class Ritual { Channel, Sacrifice, Either };
struct Rules
{
    Costs costs;
    TowerTree tree;
    OathTuning tuning;
    World world = World::Symbiosis;
    Ritual ritual = Ritual::Channel;
    bool autonomy = false, casting = false;
    int advancePercent = 85, repeatPercent = 65, deliveryInterval = 5;
    int regroupSeconds = 30;
    int protectedCoins = 300, raidCap = 80, offlineMinutes = 30, returnNodeMinutes = 0;
};
struct Rollout
{
    std::array<int, 3> worlds{100, 0, 0}, rituals{100, 0, 0};
    int autonomy = 0, casting = 0;
    MachineTuning machine;
    Rules economy;
    bool separateRelease = false;
    bool parse(const std::string& json);
    bool parseRelease(const std::string& json);
    Rules resolve(uint32_t player) const;
};
}

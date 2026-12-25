#pragma once

#include <array>
#include <vector>

namespace oath
{
enum Part { Ring, Motor, Brake, Winch, Lens, Tracker, Range, Computer, Stabilizer, Command, Core, PartCount };
constexpr int BRANCHES = 4;
// 消费和手记使用相同的稳定键，显示名或卡片顺序可以独立调整。
inline constexpr std::array<const char*, PartCount> PART_KEYS{
    "ring", "motor", "brake", "winch", "lens", "tracker", "range", "computer", "stabilizer", "command", "core"};
inline constexpr std::array<const char*, BRANCHES> BRANCH_KEYS{"descent", "shelter", "judgment", "return"};
enum class Token { Coins, Crystals, Faith };
struct Fee
{
    Token currency = Token::Coins;
    int amount = -1; // negative means unavailable
};
struct CostTable
{
    Token currency = Token::Coins;
    std::vector<int> costs{7};
    int increment = 2;
    Fee at(int step) const;
};

// Defaults also support the original v1 rollout document, which had no cost tables.
struct Costs
{
    CostTable promote{Token::Coins,{0,25,65,140,280,500},0};
    std::array<CostTable,PartCount> improve{};
    CostTable repair{Token::Coins,{5,10,15,20,25,30,35,40},0};
    CostTable offer{Token::Coins,{15,15,15,15},0};
    std::array<CostTable,BRANCHES> learn;
    int mechanicalPercent = 80, offerReduction = 7, learnReduction = 1, prayerGain = 2;
    Costs() { learn.fill({Token::Faith,{3,6,6,12},0}); }
};
}

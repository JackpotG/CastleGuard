#pragma once
#include "Oath/OathRules.h"
#include "Progression/EconomyModel.h"
#include "Campaign/CampaignConfig.h"
#include "Campaign/CampaignProgressionModel.h"
#include <array>

namespace oath
{
enum class Policy { Wall, Fast, Ranged, Healer, Weak, Bomber, AvoidShield, Crowd, Count };
enum class Path { Balanced, Mechanical, Divine };
enum class Order { Rest, Advance, Repeat };
enum class Stop { None, Boss, Complete, Breach, Manual, Disabled, Reward, Changed };
enum class Action { Promote, Improve, Repair, Pray, Offer, Learn, Select, ChangePath,
                    Priority, Reserve, Casting, Boss, Hold, Auto, Sacrifice };
struct Machine
{
    int tier = 0;
    std::array<int, PartCount> levels{}, damage{};
    int cap() const;
    int floorLevel() const;
    static int requiredTier(int part);
    static int supplyPart(int part);
    int efficiency(int part) const;
    float power(int part) const;
    bool functional(int part) const;
    bool promote();
    void breakPart(uint32_t roll, MonsterType cause, bool overloaded);
};
struct Orders
{
    Policy priority = Policy::Wall;
    bool attackBoss = false, hold = false, autoBow = false, cast = false, sacrifice = false;
    int reserve = 25;
};
struct Faith
{
    int points = 0, prayers = 0, offered = 0, selected = 0;
    Path path = Path::Balanced;
    // One bit per node. Both middle nodes are available, either opens the capstone.
    std::array<int, BRANCHES> tree{};
    bool learned(int branch, int node) const { return (tree[branch] & (1 << node)) != 0; }
    int reward(World world, bool first, bool boss, bool rescued, bool automatic);
};
struct Expedition
{
    Order order = Order::Rest;
    std::string level;
    int64_t startMs = 0;
    int transit = 0, trips = 0;
    bool active() const { return order != Order::Rest; }
};
struct Report
{
    Stop stop = Stop::None;
    int stage = 0, wave = 0, wins = 0, wall = 0, shots = 0, hits = 0;
    int gathered = 0, costs = 0, delivered = 0, lost = 0, raided = 0, faith = 0;
};
struct Outcome
{
    bool delegated = false, rescued = false, overloaded = false, boss = false;
    int gross = 0, wave = 1, wall = 0, hits = 0, shots = 0, protection = 0;
    MonsterType cause = MonsterType::Normal;
    int64_t nextMs = 0;
};
struct Progress
{
    uint32_t player = 0, rolls = 0;
    Machine machine;
    Orders orders;
    Faith faith;
    Expedition trip;
    Report report;
    Rules rules;
    Fee quote(Action action, int index = 0) const;
    int price(Action action, int index = 0) const { return quote(action,index).amount; }
    bool act(Action action, int index, EconomyModel& wallet);
    bool start(Order order, const std::vector<LevelConfig>& levels, int next,
               const CampaignProgressionState& campaign, int64_t now, int repeatStage = 0);
    void stop(Stop reason, EconomyModel& wallet);
    void settle(EconomyModel& wallet, SettlementSummary& result, int stage, const Outcome& outcome,
                const std::vector<LevelConfig>& levels, int next, const CampaignProgressionState& campaign);
    void deliver(EconomyModel& wallet);
    std::string encode() const;
    void restore(const std::string& text);
private:
    Stop route(const std::vector<LevelConfig>& levels, int next, const CampaignProgressionState& campaign);
};
}

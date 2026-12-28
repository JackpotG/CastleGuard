#include "Oath/OathProgress.h"
#include "Progression/SaturatingInt.h"
#include <algorithm>

namespace oath
{
namespace
{
Stop gate(const LevelConfig& level, const CampaignProgressionState& campaign)
{
    switch (level.requiredAttendance(campaign.personalBossWins))
    {
    case Attendance::Tutorial: return Stop::Tutorial;
    case Attendance::Story: return Stop::Story;
    case Attendance::Boss: return Stop::Boss;
    default: return Stop::None;
    }
}
uint32_t draw(uint32_t player, uint32_t& rolls)
{
    uint32_t r = player + ++rolls * 2654435769U;
    r ^= r >> 16;
    r *= 2246822519U;
    return r ^ (r >> 13);
}
}
Stop Progress::checkTrip(const std::vector<LevelConfig>& levels, int next,
                         const CampaignProgressionState& campaign) const
{
    if (!rules.autonomy || !machine.tier) return Stop::Disabled;
    if (!trip.active() || next < 1 || next > int(levels.size())) return Stop::Changed;
    for (const auto& level : levels)
    {
        if (level.id != trip.level) continue;
        const bool cleared = campaign.cleared.count(level.id);
        if (cleared ? trip.order != Order::Repeat : level.id != levels[next-1].id) return Stop::Changed;
        return gate(level, campaign);
    }
    return Stop::Changed;
}

Stop Progress::route(const std::vector<LevelConfig>& levels, int next, const CampaignProgressionState& campaign)
{
    if (!rules.autonomy || !machine.tier) return Stop::Disabled;
    if (next < 1 || next > int(levels.size())) return Stop::Changed;
    if (trip.order == Order::Repeat)
    {
        if (!trip.level.empty()) return checkTrip(levels, next, campaign);
        for (int i = next - 1; i >= 0; --i)
            if (campaign.cleared.count(levels[i].id) && gate(levels[i], campaign) == Stop::None)
            {
                trip.level = levels[i].id;
                return Stop::None;
            }
        return Stop::Changed;
    }
    const auto& target = levels[next - 1];
    if (campaign.cleared.count(target.id)) return Stop::Complete;
    const auto reason = gate(target, campaign);
    if (reason == Stop::None) trip.level = target.id;
    return reason;
}

bool Progress::start(Order order, const std::vector<LevelConfig>& levels, int next,
                     const CampaignProgressionState& campaign, int64_t now, int repeatStage)
{
    if (order == Order::Rest || trip.active() || now <= 0) return false;
    trip = {order, {}, now};
    if (order == Order::Repeat && repeatStage)
    {
        if (repeatStage < 1 || repeatStage > int(levels.size())) { trip = {}; return false; }
        trip.level = levels[repeatStage - 1].id;
    }
    if (route(levels, next, campaign) != Stop::None)
    {
        trip = {};
        return false;
    }
    report = {};
    return true;
}

void Progress::deliver(EconomyModel& wallet)
{
    wallet.grantCoins(trip.transit);
    report.delivered = addClamped(report.delivered, trip.transit);
    trip.transit = trip.trips = 0;
}
void Progress::stop(Stop reason, EconomyModel& wallet)
{
    if (!trip.active()) return;
    deliver(wallet);
    trip = {};
    report.stop = reason;
}

void Outcome::commitBossVictories(CampaignProgressionModel& campaign, bool victory, bool away) const
{
    // 亲自操弓、全场未委托且最终守住城墙。只记实战击败的种类，避免按关卡表推断。
    if (!victory || away || delegated || !manualShot) return;
    for (auto type : slainBosses) campaign.recordBossVictory(type);
}

void Progress::settle(EconomyModel& wallet, SettlementSummary& result, int stage, const Outcome& out,
                      const std::vector<LevelConfig>& levels, int next, const CampaignProgressionState& campaign)
{
    if (!result.committed) return;
    const bool away = trip.active();
    const int devotion = result.victory ? faith.reward(rules.world, result.stageAdvanced, !out.slainBosses.empty(),
                                                        out.rescued, away) : 0;
    if (!away && !out.delegated) return;
    if (!away) report = {};
    report.stage = stage;
    report.wave = out.wave;
    report.wall = out.wall;
    report.shots = addClamped(report.shots, out.shots);
    report.hits = addClamped(report.hits, out.hits);
    report.faith = addClamped(report.faith, devotion);
    report.wins = addClamped(report.wins, result.victory ? 1 : 0);
    if (!result.victory)
    {
        machine.breakPart(draw(player, rolls), out.cause, out.overloaded);
        report.stop = Stop::Breach;
    }
    if (!away)
    {
        report.gathered = report.delivered = result.coinsEarned;
        return;
    }

    // The wallet discarded the run. Only goods that actually arrive are spendable.
    const int rate = result.stageAdvanced ? rules.advancePercent : rules.repeatPercent;
    const int collected = out.protection & 8 ? 0 : int(int64_t(out.gross) * rate / 100);
    report.gathered = addClamped(report.gathered, collected);
    report.costs = addClamped(report.costs, out.gross - collected);
    trip.transit = addClamped(trip.transit, collected);
    if (!result.victory)
    {
        const int loss = trip.transit / ((out.protection & 2) ? 5 : (out.protection & 1) ? 3 : 2);
        report.lost = loss;
        trip.transit -= loss;
        if (draw(player, rolls) % 100 < 40)
        {
            const int exposed = std::max(0, wallet.totalCoins() - rules.protectedCoins * ((out.protection & 4) ? 2 : 1));
            report.raided = std::min(rules.raidCap, exposed / 5);
            wallet.spendCoins(report.raided);
        }
        stop(Stop::Breach, wallet);
    }
    else
    {
        if (++trip.trips >= rules.deliveryInterval) deliver(wallet);
        trip.startMs = out.nextMs;
        if (!trip.startMs) stop(Stop::Manual, wallet);
        else if (result.stageAdvanced && !campaign.rewarded.count(trip.level)) stop(Stop::Reward, wallet);
        else
        {
            const Stop reason = route(levels, next, campaign);
            if (reason != Stop::None) stop(reason, wallet);
        }
    }
}
}

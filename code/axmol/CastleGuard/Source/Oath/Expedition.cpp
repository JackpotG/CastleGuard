#include "Oath/OathProgress.h"
#include "Progression/SaturatingInt.h"
#include <algorithm>

namespace oath
{
namespace
{
bool hasBoss(const LevelConfig& level)
{
    for (const auto& wave : level.waves)
        for (const auto& group : wave.groups)
            for (int i = 0; i < group.count; ++i)
                if (isBossMonster(group.monsterTypeAt(i))) return true;
    return false;
}
uint32_t draw(uint32_t player, uint32_t& rolls)
{
    uint32_t r = player + ++rolls * 2654435769U;
    r ^= r >> 16;
    r *= 2246822519U;
    return r ^ (r >> 13);
}
}
Stop Progress::route(const std::vector<LevelConfig>& levels, int next, const CampaignProgressionState& campaign)
{
    if (!rules.autonomy || !machine.tier) return Stop::Disabled;
    if (next < 1 || next > int(levels.size())) return Stop::Changed;
    if (trip.order == Order::Repeat && !trip.level.empty())
        return campaign.cleared.count(trip.level) ? Stop::None : Stop::Changed;
    const auto& target = levels[next - 1];
    const bool complete = campaign.cleared.count(target.id);
    if (trip.order == Order::Advance)
    {
        if (!complete && (orders.attackBoss || !hasBoss(target)))
        {
            trip.level = target.id;
            return Stop::None;
        }
        if (!orders.hold) return complete ? Stop::Complete : Stop::Boss;
        trip.order = Order::Repeat;
    }
    for (int i = next - 1; i >= 0; --i)
        if (campaign.cleared.count(levels[i].id) && (orders.attackBoss || !hasBoss(levels[i])))
        {
            trip.level = levels[i].id;
            return Stop::None;
        }
    return Stop::Boss;
}
bool Progress::start(Order order, const std::vector<LevelConfig>& levels, int next,
                     const CampaignProgressionState& campaign, int64_t now, int repeatStage)
{
    if (order == Order::Rest || trip.active() || now <= 0) return false;
    if (order == Order::Repeat && repeatStage)
    {
        if (!rules.autonomy || !machine.tier || repeatStage < 1 || repeatStage > int(levels.size())) return false;
        const auto& level = levels[repeatStage - 1];
        if ((!campaign.cleared.count(level.id) && repeatStage != next) ||
            (!orders.attackBoss && hasBoss(level))) return false;
        trip = {order, level.id, now};
        report = {};
        return true;
    }
    trip = {order, {}, now};
    const Stop reason = route(levels, next, campaign);
    if (reason != Stop::None)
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

void Progress::settle(EconomyModel& wallet, SettlementSummary& result, int stage, const Outcome& out,
                      const std::vector<LevelConfig>& levels, int next, const CampaignProgressionState& campaign)
{
    if (!result.committed) return;
    const bool away = trip.active();
    const int devotion = result.victory ? faith.reward(rules.world, result.stageAdvanced, out.boss,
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

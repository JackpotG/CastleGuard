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
    const int before = wallet.totalCoins();
    wallet.grantCoins(trip.transit);
    report.delivered = addClamped(report.delivered, wallet.totalCoins() - before);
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
    const bool dispatched = trip.active();
    const auto& t = rules.tuning;
    const int devotion = result.victory ? faith.reward(rules.world, result.stageAdvanced, !out.slainBosses.empty(),
                                                        out.rescued, dispatched, t) : 0;
    if (!dispatched && !out.delegated) return;
    if (!dispatched) report = {};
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
    if (!dispatched)
    {
        report.gathered = report.delivered = result.coinsEarned;
        return;
    }

    // 派遣决定谁在推进，离线补算才决定是否承担搜集与运输风险。
    const bool offline = journal.catchingUp();
    const int rate = !offline ? 100 : result.stageAdvanced ? rules.advancePercent : rules.repeatPercent;
    const int collected = int(int64_t(out.gross) * rate / 100);
    report.gathered = addClamped(report.gathered, collected);
    report.costs = addClamped(report.costs, out.gross - collected);
    trip.transit = addClamped(trip.transit, collected);
    if (!offline)
    {
        deliver(wallet);
        trip.absentSince = 0;
    }
    if (!result.victory && offline)
    {
        // 离线时无法点击神迹，携带归途的守军沿用已研习的护送和封库效果。
        const int protection = out.protection | (faith.selected == 3 ? faith.tree[3] : 0);
        const int loss = trip.transit / ((protection & 2) ? t.escortDivisor :
                                        (protection & 1) ? t.lampDivisor : t.lossDivisor);
        report.lost = loss;
        trip.transit -= loss;
        if (draw(player, rolls) % 100 < unsigned(t.raidChance))
        {
            const int exposed = std::max(0, wallet.totalCoins() - rules.protectedCoins * ((protection & 4) ? 2 : 1));
            report.raided = std::min(rules.raidCap, int(int64_t(exposed) * t.raidPercent / 100));
            wallet.spendCoins(report.raided);
        }
    }
    if (!result.victory) stop(Stop::Breach, wallet);
    else
    {
        if (offline && ++trip.trips >= rules.deliveryInterval) deliver(wallet);
        trip.startMs = out.nextMs;
        if (!trip.startMs) stop(Stop::Manual, wallet);
        else if (result.stageAdvanced && !campaign.rewarded.count(trip.level)) stop(Stop::Reward, wallet);
        else
        {
            const Stop reason = route(levels, next, campaign);
            if (reason != Stop::None) stop(reason, wallet);
            else trip.regroupSeconds = rules.regroupSeconds;
        }
    }
}
}

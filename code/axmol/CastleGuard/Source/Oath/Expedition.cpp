#include "Oath/OathProgress.h"
#include "Progression/SaturatingInt.h"
#include <algorithm>
#include <limits>

namespace oath
{
namespace
{
Stop gate(Attendance presence)
{
    switch (presence)
    {
    case Attendance::Tutorial: return Stop::Tutorial;
    case Attendance::Story: return Stop::Story;
    case Attendance::Boss: return Stop::Boss;
    default: return Stop::None;
    }
}
bool awaitsPresence(Stop reason)
{
    return reason == Stop::Boss || reason == Stop::Story || reason == Stop::Tutorial;
}
uint32_t draw(uint32_t player, uint32_t& rolls)
{
    uint32_t r = player + ++rolls * 2654435769U;
    r ^= r >> 16;
    r *= 2246822519U;
    return r ^ (r >> 13);
}
}
bool Report::requestsSummons(int next, Attendance presence) const
{
    return stage == next && (stop == Stop::Boss || stop == Stop::Story) && stop == gate(presence);
}

TripCheck Progress::checkTrip(const std::vector<LevelConfig>& levels, int next,
                             const CampaignProgressionState& campaign) const
{
    const auto it = std::find_if(levels.begin(), levels.end(), [&](const auto& level) { return level.id == trip.level; });
    const int stage = it == levels.end() ? 0 : int(it - levels.begin()) + 1;
    if (!rules.autonomy || !machine.tier) return {Stop::Disabled, stage};
    if (!trip.active() || !stage || next < 1 || next > int(levels.size())) return {Stop::Changed, stage};
    const bool cleared = campaign.cleared.count(it->id);
    if (cleared ? trip.order != Order::Repeat : stage != next) return {Stop::Changed, stage};
    return {gate(it->presence), stage};
}

void Progress::reconcilePendingStop(const std::vector<LevelConfig>& levels, int next)
{
    if (!journal.pending()) return;
    // 旧版坚守收据记的是截止时的目标，汇总仍可能停留在上一场。
    const auto& receipt = journal.entries().front();
    if (report.stop == Stop::Vigil && receipt.stop == Stop::Vigil)
    {
        report.stage = receipt.stage;
        report.wave = 0;
        return;
    }
    // 旧版把上一场的关号和波次写在求援原因前。仅在未读且战斗回顾能证明时修正。
    if (!awaitsPresence(report.stop) || !report.wave || history.entries().empty()) return;
    if (report.stage < 1 || report.stage != next - 1 || next > int(levels.size())) return;
    const auto& last = history.entries().front();
    if (!last.victory || last.route != Order::Advance || last.stage != report.stage ||
        last.level != levels[report.stage-1].id || gate(levels[next-1].presence) != report.stop) return;
    if (!journal.correctPendingStage(report.stop, report.stage, next)) return;
    report.stage = next;
    report.wave = 0;
}

void Progress::reconcileTrip(EconomyModel& wallet, const std::vector<LevelConfig>& levels,
                             const CampaignProgressionModel& campaign, int64_t now)
{
    const int next = campaign.nextStage();
    if (!trip.active()) return reconcilePendingStop(levels, next);
    auto check = checkTrip(levels, next, campaign.state());
    if (trip.startMs == 0) check.reason = Stop::Takeover;
    else if (trip.startMs < 0) check.reason = Stop::Changed;
    else if (campaign.pendingRewardStage()) check.reason = Stop::Reward;
    if (check.reason == Stop::None) return;

    // 旧指令被拦下时只交付已有的在途物资。关前等候归属原目标，不能改成当前主线关。
    const int delivered = stop(check.reason, wallet, check.stage ? check.stage : next);
    // 钱包已满或上一趟刚好运回时，也要把未读战报里的在途余额和停因同步到本次结果。
    if (delivered || awaitsPresence(check.reason) || journal.pending())
    {
        journal.begin(now);
        journal.record({0, check.reason, report.stage, 0, delivered});
        journal.finish();
    }
}

TripCheck Progress::route(const std::vector<LevelConfig>& levels, int next, const CampaignProgressionState& campaign)
{
    if (!rules.autonomy || !machine.tier) return {Stop::Disabled};
    if (next < 1 || next > int(levels.size())) return {Stop::Changed};
    if (trip.order == Order::Repeat)
    {
        if (!trip.level.empty()) return checkTrip(levels, next, campaign);
        for (int i = next - 1; i >= 0; --i)
            if (campaign.cleared.count(levels[i].id) && gate(levels[i].presence) == Stop::None)
            {
                trip.level = levels[i].id;
                return {Stop::None, i + 1};
            }
        return {Stop::Changed};
    }
    const auto& target = levels[next - 1];
    if (campaign.cleared.count(target.id)) return {Stop::Complete};
    const auto reason = gate(target.presence);
    if (reason == Stop::None) trip.level = target.id;
    return {reason, next};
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
    if (route(levels, next, campaign).reason != Stop::None)
    {
        trip = {};
        return false;
    }
    report = {};
    return true;
}

bool Progress::canRecallCargo() const
{
    return rules.autonomy && faith.canRecallCargo() && trip.active() && trip.startMs > 0 &&
           !journal.catchingUp() && !journal.pending() && trip.transit > 0;
}

int Progress::recallCargo(EconomyModel& wallet)
{
    return canRecallCargo() ? deliver(wallet) : -1;
}

int Progress::deliver(EconomyModel& wallet)
{
    const int cargo = int(std::min<int64_t>(trip.transit, std::numeric_limits<int>::max()));
    const int delivered = wallet.grantCoins(cargo);
    report.delivered = addClamped<int64_t>(report.delivered, delivered);
    trip.transit = trip.trips = 0;
    return delivered;
}
int Progress::stop(Stop reason, EconomyModel& wallet, int stoppedStage)
{
    if (!trip.active()) return 0;
    const int delivered = deliver(wallet);
    trip = {};
    report.stop = reason;
    if (stoppedStage > 0)
    {
        report.stage = stoppedStage;
        report.wave = 0;
    }
    return delivered;
}

Control Outcome::control(bool dispatched) const
{
    if (takeover == Takeover::Crisis) return Control::Rescue;
    if (!delegated && !dispatched) return Control::Divine;
    return takeover == Takeover::Ordinary || stats.player.shots ? Control::Shared : Control::Automatic;
}

void Progress::settle(EconomyModel& wallet, SettlementSummary& result, int stage, const Outcome& out,
                      const std::vector<LevelConfig>& levels, int next, const CampaignProgressionState& campaign)
{
    if (!result.committed) return;
    const bool dispatched = trip.active();
    const auto& t = rules.tuning;
    const int devotion = result.victory ? faith.reward(rules.world, result.stageAdvanced, !out.slainBosses.empty(),
                                                        out.rescued, dispatched, t) : 0;
    if (stage > 0 && stage <= int(levels.size()))
    {
        // 战中不能改装，必须在下面结算损伤之前读取本场绞盘效率。
        const WatchSetup setup{out.towers, machine.efficiency(Winch)};
        history.record({levels[stage-1].id, stage, out.wave, out.wall, result.victory, out.control(dispatched),
                        machine.tier, orders.priority, trip.order, out.stats, setup});
    }
    if (!dispatched && !out.delegated) return;
    if (!dispatched) report = {};
    report.stage = stage;
    report.wave = out.wave;
    report.wall = out.wall;
    report.shots = addClamped(report.shots, out.stats.machine.shots);
    report.hits = addClamped(report.hits, out.stats.machine.hits);
    report.faith = addClamped(report.faith, devotion);
    report.wins = addClamped(report.wins, result.victory ? 1 : 0);
    if (!result.victory)
    {
        machine.breakPart(draw(player, rolls), out.cause, out.overloaded);
        report.stop = Stop::Breach;
    }
    if (!dispatched)
    {
        report.gathered = out.gross;
        report.delivered = result.coinsEarned;
        return;
    }

    // 派遣决定谁在推进，离线补算才决定是否承担搜集与运输风险。
    const bool offline = journal.catchingUp();
    const int rate = !offline ? 100 : result.stageAdvanced ? rules.advancePercent : rules.repeatPercent;
    const int64_t collected = int64_t(out.gross) * rate / 100;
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
        // 归途随研习常驻，离线城破时只读取归途树，与携带的战斗神迹无关。
        const int divisor = faith.learned(Faith::ReturnBranch, 1) ? t.escortDivisor :
                            faith.learned(Faith::ReturnBranch, 0) ? t.lampDivisor : t.lossDivisor;
        report.lost = trip.transit / divisor;
        trip.transit -= report.lost;
        // 本场零掉落只承担已有车队的途损和机件战损。保留原掷骰顺序供旧档续战。
        const auto raidRoll = draw(player, rolls) % 100;
        if (out.gross > 0 && raidRoll < unsigned(t.raidChance))
        {
            const int protectedCoins = rules.protectedCoins * (faith.learned(Faith::ReturnBranch, 2) ? 2 : 1);
            const int exposed = std::max(0, wallet.totalCoins() - protectedCoins);
            report.raided = std::min(rules.raidCap, int(int64_t(exposed) * t.raidPercent / 100));
            wallet.spendCoins(report.raided);
        }
    }
    if (!result.victory) stop(Stop::Breach, wallet);
    else
    {
        if (offline && ++trip.trips >= rules.deliveryInterval) deliver(wallet);
        trip.startMs = out.nextMs;
        if (!trip.startMs) stop(out.takeover == Takeover::None ? Stop::Manual : Stop::Takeover, wallet);
        else if (result.stageAdvanced && !campaign.rewarded.count(trip.level)) stop(Stop::Reward, wallet);
        else
        {
            const auto check = route(levels, next, campaign);
            if (check.reason != Stop::None) stop(check.reason, wallet, check.stage);
            else trip.regroupSeconds = rules.regroupSeconds;
        }
    }
}
}

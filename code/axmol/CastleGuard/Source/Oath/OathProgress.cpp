#include "Oath/OathProgress.h"
#include "Progression/SaturatingInt.h"
#include <algorithm>

namespace oath
{
int Machine::floorLevel() const { return tier ? tuning.floorLevels[tier-1] : 0; }
int Machine::cap() const { return tier ? tuning.levelCaps[tier-1] : 0; }
int Machine::requiredTier(int part) const
{
    if (part < 0 || part >= PartCount) return 0;
    // The first five parts are needed even to aim and fire a wooden bow.
    return part < Tracker ? 1 : tuning.unlockTiers[part-Tracker];
}
int Machine::supplyPart(int part)
{
#define OATH_LINK(source, target) if (part == target) return source;
#include "Oath/MachineLinks.def"
#undef OATH_LINK
    return -1;
}
bool Machine::promote()
{
    if (tier >= 6) return false;
    ++tier;
    for (int i = 0; i < PartCount; ++i)
        restorePart(i, savedLevel(i), savedDamage(i));
    return true;
}

int Machine::savedLevel(int i) const { return std::max(levels[i], _storedLevels[i]); }
int Machine::savedDamage(int i) const { return levels[i] ? damage[i] : _storedDamage[i]; }

void Machine::restorePart(int i, int level, int loss)
{
    _storedLevels[i] = level;
    _storedDamage[i] = loss;
    if (tier < requiredTier(i)) return;
    levels[i] = std::clamp(level, floorLevel(), cap());
    damage[i] = loss;
}

int Machine::efficiency(int i) const
{
    if (i < 0 || i >= PartCount || !levels[i]) return 0;
    const int source = supplyPart(i);
    const int supply = source < 0 ? 100 : 100 - damage[source] * tuning.supplyPenalty / 100;
    return std::min(100 - damage[i], supply);
}
bool Machine::functional(int part) const { return efficiency(part) >= tuning.functionalPercent; }
float Machine::power(int part) const { return levels[part] * efficiency(part) * .01f; }

void Machine::breakPart(uint32_t roll, MonsterType cause, bool overloaded)
{
    int total = 0;
    int weights[PartCount]{};
    for (int i = 0; i < PartCount; ++i)
    {
        if (!levels[i] || damage[i] >= 80) continue;
        const bool exposed = (overloaded && i == Core) ||
            (cause == MonsterType::Bomber && (i == Ring || i == Winch)) ||
            (cause == MonsterType::Ranged && i == Lens);
        total += weights[i] = exposed ? tuning.exposedWeight : 1;
    }
    if (!total) return;
    int pick = roll % total;
    for (int i = 0; i < PartCount; ++i)
        if ((pick -= weights[i]) < 0)
        {
            const int steps = tuning.damageMin + int((roll >> 12) % (tuning.damageMax - tuning.damageMin + 1));
            damage[i] = std::min(80, damage[i] + steps * 10);
            return;
        }
}

void Faith::restoreSelection(int branch)
{
    // 旧档可能携带归途。按固定顺序补选已学的战斗神迹，尚未研习时只定位到首页。
    if (canEquip(branch)) { selected = branch; return; }
    selected = 0;
    for (int i = 0; i < ReturnBranch; ++i)
        if (canEquip(i)) { selected = i; break; }
}

int Faith::reward(World world, bool first, bool boss, bool rescued, bool automatic, const OathTuning& tuning)
{
    const int devotion = first ? tuning.firstFaith + (boss ? tuning.bossFaith : 0) : 0;
    const int aid = rescued ? (world == World::Independent ? tuning.independentFaith : tuning.rescueFaith) : 0;
    const int gain = devotion + aid + (automatic && world == World::Symbiosis ? tuning.delegatedFaith : 0);
    const int before = points;
    points = addClamped(points, gain);
    // Prayer is earned by defending the city, never by toggling control.
    if (prayers < tuning.prayerCap && (!automatic || world != World::Independent || first || rescued))
        ++prayers;
    return points - before;
}

bool Progress::act(Action action, int index, EconomyModel& wallet, int stage)
{
    if (trip.active()) return false;
    const auto fee = quote(action,index,stage);
    if (fee.amount < 0) return false;
    if (fee.amount > 0)
    {
        switch (fee.currency)
        {
        case Token::Coins: if (!wallet.spendCoins(fee.amount)) return false; break;
        case Token::Crystals: if (!wallet.spendCrystals(fee.amount)) return false; break;
        case Token::Faith:
            if (faith.points < fee.amount) return false;
            faith.points -= fee.amount;
            break;
        }
    }
    switch (action)
    {
    case Action::Promote: return machine.promote();
    case Action::Improve: ++machine.levels[index]; break;
    case Action::Grow:
        ++growth.levels[rules.tree.nodes[index].id];
        growth.apply(rules.tree,machine.tuning,rules.tuning);
        break;
    case Action::Repair: machine.damage[index] = 0; break;
    case Action::Learn:
        faith.tree[index / 4] |= 1 << (index % 4);
        if (faith.canEquip(index / 4)) faith.selected = index / 4;
        break;
    case Action::Offer: faith.offered |= 1 << index; break;
    case Action::Pray:
        if (!faith.prayers) return false;
        --faith.prayers;
        faith.points = addClamped(faith.points, rules.costs.prayerGain);
        break;
    case Action::Select:
        faith.selected = index;
        break;
    case Action::ChangePath:
        if (rules.world != World::Branch) return false;
        faith.path = static_cast<Path>((int(faith.path) + 1) % 3);
        break;
    case Action::Priority: orders.priority = static_cast<Policy>((int(orders.priority) + 1) % int(Policy::Count)); break;
    case Action::Reserve: orders.reserve = (orders.reserve + 25) % 100; break;
    case Action::Casting:
        if (!rules.casting) return false;
        orders.cast = !orders.cast;
        break;
    case Action::Sacrifice:
        if (!rules.casting || rules.ritual != Ritual::Either) return false;
        orders.sacrifice = !orders.sacrifice;
        break;
    case Action::Auto:
        if (!machine.tier) return false;
        orders.autoBow = !orders.autoBow;
        break;
    default: return false;
    }
    return true;
}
}

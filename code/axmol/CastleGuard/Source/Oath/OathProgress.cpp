#include "Oath/OathProgress.h"
#include "Progression/SaturatingInt.h"
#include <algorithm>

namespace oath
{
namespace
{
constexpr int CAPS[] = {0, 5, 10, 20, 30, 45, 60};
constexpr int BASE[] = {0, 1, 3, 10, 15, 24, 36};
constexpr int REQUIRED[] = {1, 1, 1, 1, 1, 2, 3, 3, 2, 4, 5};
}
int Machine::floorLevel() const { return BASE[tier]; }
int Machine::cap() const { return CAPS[tier]; }
int Machine::requiredTier(int part) { return part >= 0 && part < PartCount ? REQUIRED[part] : 0; }
int Machine::supplyPart(int part)
{
    if (part == Winch) return Ring;
    if (part == Computer || part == Command) return Lens;
    if (part == Stabilizer) return Brake;
    return -1;
}
bool Machine::promote()
{
    if (tier >= 6) return false;
    ++tier;
    for (int i = 0; i < PartCount; ++i)
        if (tier >= REQUIRED[i]) levels[i] = std::max(levels[i], floorLevel());
    return true;
}

int Machine::efficiency(int i) const
{
    if (i < 0 || i >= PartCount || !levels[i]) return 0;
    const int source = supplyPart(i);
    const int supply = source < 0 ? 100 : 100 - damage[source] / 2;
    return std::min(100 - damage[i], supply);
}
bool Machine::functional(int part) const { return efficiency(part) >= 75; }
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
        total += weights[i] = exposed ? 4 : 1;
    }
    if (!total) return;
    int pick = roll % total;
    for (int i = 0; i < PartCount; ++i)
        if ((pick -= weights[i]) < 0)
        {
            damage[i] = std::min(80, damage[i] + 30 + int((roll >> 12) % 3) * 10);
            return;
        }
}

int Faith::reward(World world, bool first, bool boss, bool rescued, bool automatic)
{
    const int devotion = first ? 5 + (boss ? 5 : 0) : 0;
    const int aid = rescued ? (world == World::Independent ? 5 : 3) : 0;
    const int gain = devotion + aid + (automatic && world == World::Symbiosis ? 1 : 0);
    points = addClamped(points, gain);
    // Prayer is earned by defending the city, never by toggling control.
    if (!automatic || world != World::Independent || first || rescued)
        prayers = std::min(10, prayers + 1);
    return gain;
}

bool Progress::act(Action action, int index, EconomyModel& wallet)
{
    if (trip.active()) return false;
    const auto fee = quote(action,index);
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
    case Action::Repair: machine.damage[index] = 0; break;
    case Action::Learn:
        faith.tree[index / 4] |= 1 << (index % 4);
        faith.selected = index / 4;
        break;
    case Action::Offer: faith.offered |= 1 << index; break;
    case Action::Pray:
        if (!faith.prayers) return false;
        --faith.prayers;
        faith.points = addClamped(faith.points, rules.costs.prayerGain);
        break;
    case Action::Select:
        if (index < 0 || index >= BRANCHES || !faith.tree[index] || (index == 3 && !rules.autonomy)) return false;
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
    case Action::Boss:
        if (!rules.autonomy) return false;
        orders.attackBoss = !orders.attackBoss;
        break;
    case Action::Hold:
        if (!rules.autonomy) return false;
        orders.hold = !orders.hold;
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

#include "Oath/OathProgress.h"
#include "Progression/PurchaseCost.h"

namespace oath
{
Fee CostTable::at(int step) const
{
    return {currency, purchaseCost(costs, increment, step)};
}

Fee Progress::quote(Action action,int i) const
{
    const auto& c = rules.costs;
    const bool branch = rules.world == World::Branch;
    const bool divine = branch && faith.path == Path::Divine;
    auto machineCost = [&](Fee fee) {
        if (branch && faith.path == Path::Mechanical) fee.amount = int(int64_t(fee.amount) * c.mechanicalPercent / 100);
        return fee;
    };
    auto devotion = [&](Fee fee,int discount) {
        if (divine) fee.amount = std::max(0,fee.amount-discount);
        return fee;
    };
    switch (action)
    {
    case Action::Promote:
        return machine.tier < 6 ? machineCost(c.promote.at(machine.tier)) : Fee{};
    case Action::Improve:
        if (i < 0 || i >= PartCount || !machine.levels[i] || machine.levels[i] >= machine.cap()) return {};
        return machineCost(c.improve[i].at(machine.levels[i]-1));
    case Action::Repair:
        if (i < 0 || i >= PartCount || !machine.damage[i]) return {};
        return c.repair.at((machine.damage[i]-1)/10);
    case Action::Offer:
        if (i < 0 || i >= BRANCHES || (faith.offered & (1 << i)) || (i == 3 && !rules.autonomy)) return {};
        return devotion(c.offer.at(i),c.offerReduction);
    case Action::Learn:
    {
        if (i < 0 || i >= BRANCHES * 4) return {};
        const int b = i / 4, n = i % 4;
        const int known = faith.tree[b];
        if (!(faith.offered & (1 << b)) || faith.learned(b,n) || (b == 3 && !rules.autonomy) ||
            (n && !(known & 1)) || (n == 3 && !(known & 6))) return {};
        return devotion(c.learn[b].at(n),c.learnReduction);
    }
    default: return {Token::Coins,0};
    }
}
}

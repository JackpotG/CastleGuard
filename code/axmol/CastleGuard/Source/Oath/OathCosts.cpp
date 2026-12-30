#include "Oath/OathProgress.h"
#include "Progression/PurchaseCost.h"

namespace oath
{
Fee CostTable::at(int step) const
{
    return {currency, purchaseCost(costs, increment, step)};
}

int Progress::nodeLevel(int i) const
{
    if(i<0 || i>=int(rules.tree.nodes.size())) return 0;
    if(i<TowerTree::Whole) return machine.levels[i];
    if(i==TowerTree::Whole) return machine.tier;
    if(i<TowerTree::Builtins) return faith.learned((i-TowerTree::Roots)/4,(i-TowerTree::Roots)%4);
    return growth.level(rules.tree,i);
}

bool Progress::meetsRequirements(int i,int stage) const
{
    if(i<0 || i>=int(rules.tree.nodes.size())) return false;
    const auto& node=rules.tree.nodes[i];
    if(stage<node.unlockStage || (node.branch==Faith::ReturnBranch && !rules.autonomy)) return false;
    if(node.branch>=0 && !TowerTree::isRoot(i) && !faith.learned(node.branch,0)) return false;
    if(i>=TowerTree::Builtins && node.branch<0 && !machine.tier) return false;
    if(node.prerequisites.empty()) return true;
    for(auto req:node.prerequisites)
        if((nodeLevel(req.index)>=req.level)==node.any) return node.any;
    return !node.any;
}

Fee Progress::machineCost(Fee fee) const
{
    if (rules.world==World::Branch && faith.path==Path::Mechanical)
        fee.amount=int(int64_t(fee.amount)*rules.costs.mechanicalPercent/100);
    return fee;
}

Fee Progress::quote(Action action,int i,int stage) const
{
    const auto& c = rules.costs;
    const bool branch = rules.world == World::Branch;
    const bool divine = branch && faith.path == Path::Divine;
    auto devotion = [&](Fee fee,int discount) {
        if (divine) fee.amount = std::max(0,fee.amount-discount);
        return fee;
    };
    switch (action)
    {
    case Action::Promote:
        return machine.tier < 6 && meetsRequirements(TowerTree::Whole,stage) ? machineCost(c.promote.at(machine.tier)) : Fee{};
    case Action::Improve:
        if (i < 0 || i >= PartCount || !machine.levels[i] || machine.levels[i] >= machine.cap() || !meetsRequirements(i,stage)) return {};
        return machineCost(c.improve[i].at(machine.levels[i]-1));
    case Action::Grow:
    {
        if(i<TowerTree::Builtins || !meetsRequirements(i,stage) || nodeLevel(i)>=rules.tree.cap(i)) return {};
        const auto& node=rules.tree.nodes[i];
        const auto fee=node.prices.at(nodeLevel(i));
        return node.branch<0 ? machineCost(fee) : devotion(fee,c.learnReduction);
    }
    case Action::Repair:
        if (i < 0 || i >= PartCount || !machine.damage[i]) return {};
        return c.repair.at((machine.damage[i]-1)/10);
    case Action::Select:
        return faith.canEquip(i) ? Fee{Token::Coins,0} : Fee{};
    case Action::Offer:
        if (i < 0 || i >= BRANCHES || (faith.offered & (1 << i)) || !meetsRequirements(TowerTree::miracle(i,0),stage)) return {};
        return devotion(c.offer.at(i),c.offerReduction);
    case Action::Learn:
    {
        if (i < 0 || i >= BRANCHES * 4) return {};
        const int b = i / 4, n = i % 4;
        if (!(faith.offered & (1 << b)) || faith.learned(b,n) ||
            !meetsRequirements(TowerTree::miracle(b,n),stage)) return {};
        return devotion(c.learn[b].at(n),c.learnReduction);
    }
    default: return {Token::Coins,0};
    }
}
}

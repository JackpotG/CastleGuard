#pragma once
#include "Oath/OathCosts.h"
#include "Oath/OathTuning.h"
#include "rapidjson/fwd.h"
#include <map>
#include <string>

namespace oath
{
struct TowerEffect
{
    std::string attribute;
    std::vector<double> values;
    double increment = 0;
    std::string operation="add", growth="linear";
    double at(int level) const;
};

struct TowerNode
{
    std::string id, name, description, lockedDescription, icon, lore;
    int branch = -1, row = 0, unlockStage = 0, initialLevel = 0;
    float x = .5f;
    bool any = false, infinite = false;
    struct Requirement { int index, level; };
    std::vector<Requirement> prerequisites;
    CostTable prices;
    std::vector<TowerEffect> effects;
};

// The first entries retain the existing part indices and miracle bit positions.
// Extra nodes are persisted by id, never by position or array offset.
struct TowerTree
{
    static constexpr int Whole = PartCount, Roots = Whole+1, Builtins = Roots+4*BRANCHES;
    static constexpr int LevelLimit = 1000000;
    static int miracle(int branch,int node) { return Roots+4*branch+node; }
    static bool isRoot(int i) { return i>=Roots && i<Builtins && (i-Roots)%4==0; }
    std::vector<TowerNode> nodes;
    TowerTree();
    int index(const std::string& id) const;
    int cap(int i) const;
    bool visible(int i,int branch) const;
    bool read(const rapidjson::Value& array);
    bool valid() const;
};

class TowerGrowth
{
public:
    std::map<std::string,int> levels;
    int level(const TowerTree& tree,int i) const;
    void initialize(const MachineTuning& machine,const OathTuning& oath);
    void apply(const TowerTree& tree,MachineTuning& machine,OathTuning& oath) const;
private:
    MachineTuning _machine;
    OathTuning _oath;
};
}

#include "Oath/TowerTree.h"
#include "UI/OathLayout.h"
#include "Progression/EffectCurve.h"
#include "rapidjson/document.h"
#include <cmath>
#include <set>

namespace oath
{
namespace
{
bool identifier(const std::string& id)
{
    return !id.empty() && id.size()<=64 && id[0]>='a' && id[0]<='z' &&
        id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_")==std::string::npos;
}

bool text(const rapidjson::Value& obj,const char* key,std::string& out,size_t limit)
{
    if (!obj.HasMember(key)) return true;
    const auto& v=obj[key];
    if (!v.IsString()) return false;
    out.assign(v.GetString(),v.GetStringLength());
    return out.find('\0')==std::string::npos && out.find_first_of("\r\n")==std::string::npos &&
        size_t(std::count_if(out.begin(),out.end(),[](unsigned char ch){return (ch&0xc0)!=0x80;}))<=limit;
}

bool number(const rapidjson::Value& obj,const char* key,int& out,int high)
{
    if (!obj.HasMember(key)) return true;
    const auto& v=obj[key];
    if (!v.IsUint() || v.GetUint()>unsigned(high)) return false;
    out=v.GetInt();
    return true;
}

bool readEffect(const rapidjson::Value& v,size_t count,TowerEffect& effect)
{
    if (!v.IsObject() || !text(v,"attribute",effect.attribute,64) ||
        !v.HasMember("values") || !v["values"].IsArray() || v["values"].Size()!=count ||
        !v.HasMember("increment")) return false;
    if(!text(v,"operation",effect.operation,8) || !text(v,"growth",effect.growth,12) ||
       (effect.operation!="set" && effect.operation!="add" && effect.operation!="multiply") ||
       (effect.growth!="linear" && effect.growth!="exponential")) return false;
    const bool multiply=effect.operation=="multiply";
    bool allowed=false,integral=false;
    double low=0,high=0;
#define OATH_EFFECT(owner,key) if (effect.attribute==#key) allowed=true;
#include "Oath/TowerEffects.def"
#undef OATH_EFFECT
    if (!allowed) return false;
#define OATH_INT(key,lo,hi,...) if (effect.attribute==#key) { integral=true; low=lo; high=hi; }
#define OATH_FLOAT(key,lo,hi,...) if (effect.attribute==#key) { low=lo; high=hi; }
#define OATH_ROW(...)
#include "Oath/MachineTuning.def"
#include "Oath/OathTuning.def"
#undef OATH_INT
#undef OATH_FLOAT
#undef OATH_ROW
    auto valid=[](const auto& n){return n.IsNumber() && std::abs(n.GetDouble())<=1000000;};
    if (!valid(v["increment"])) return false;
    effect.increment=v["increment"].GetDouble();
    if(effect.growth=="exponential" ? effect.increment<=0 :
        (multiply ? effect.increment<0 : integral && !v["increment"].IsInt())) return false;
    for (const auto& n:v["values"].GetArray())
    {
        if (!valid(n) || (multiply ? n.GetDouble()<=0 : integral && !n.IsInt()) ||
            (effect.operation=="set" && (n.GetDouble()<low || n.GetDouble()>high))) return false;
        effect.values.push_back(n.GetDouble());
    }
    return true;
}

bool readExtra(const rapidjson::Value& v,TowerNode& n)
{
    if (n.name.empty() || !identifier(n.id) || !v.HasMember("track") || !v["track"].IsString() ||
        !v.HasMember("levelMode") || !v.HasMember("currency") ||
        !v.HasMember("costs") || !v["costs"].IsArray() || v["costs"].Empty() || v["costs"].Size()>4096 ||
        !v.HasMember("costIncrement") || !number(v,"costIncrement",n.prices.increment,1000000) ||
        !v.HasMember("effects") || !v["effects"].IsArray() || v["effects"].Empty()) return false;
    for(int b=0;b<BRANCHES;++b) if (v["track"]==BRANCH_KEYS[b]) n.branch=b;
    if (n.branch<0 && v["track"]!="machine") return false;
    n.infinite=v["levelMode"]=="infinite";
    if (!n.infinite && v["levelMode"]!="finite") return false;
    if (v["currency"]=="faith") n.prices.currency=Token::Faith;
    else if (v["currency"]=="crystals") n.prices.currency=Token::Crystals;
    else if (v["currency"]!="coins") return false;
    n.prices.costs.clear();
    for (const auto& cost:v["costs"].GetArray())
    {
        if (!cost.IsUint() || cost.GetUint()>1000000) return false;
        n.prices.costs.push_back(cost.GetInt());
    }
    std::set<std::string> keys;
    for (const auto& e:v["effects"].GetArray())
    {
        TowerEffect effect;
        if (!readEffect(e,n.prices.costs.size(),effect) || !keys.insert(effect.attribute).second) return false;
        n.effects.push_back(std::move(effect));
    }
    return true;
}
}

TowerTree::TowerTree() : nodes(Builtins)
{
    int row=0;
    for(const auto& slots:layout::machineSlots)
    {
        const float step=layout::columnStep*(slots.size()==2 ? 2.f : 1.f);
        int column=0;
        for(int part:slots)
        {
            auto& n=nodes[part];
            n.id=part==Whole ? "machine" : std::string("part.")+PART_KEYS[part];
            n.row=row;
            n.x=.5f+(column++-(slots.size()-1)*.5f)*step/layout::width;
        }
        ++row;
    }
    for(int b=0;b<BRANCHES;++b)
        for(int k=0;k<4;++k)
        {
            auto& n=nodes[miracle(b,k)];
            n.id=std::string("miracle.")+BRANCH_KEYS[b]+"."+std::to_string(k);
            n.branch=b;
            const float offset=!k ? layout::columnX(b) : (k==1 ? -1 : k==2 ? 1 : 0)*layout::columnStep;
            n.x=.5f+offset/layout::width;
            n.row=(k+1)/2;
            if (k==3) { n.any=true; n.prerequisites={{miracle(b,1),1},{miracle(b,2),1}}; }
            else if (k) n.prerequisites={{miracle(b,0),1}};
        }
}

int TowerTree::index(const std::string& id) const
{
    for(size_t i=0;i<nodes.size();++i) if(nodes[i].id==id) return int(i);
    return -1;
}
int TowerTree::cap(int i) const
{
    if(i<Whole) return 60;
    if(i==Whole) return 6;
    if(i<Builtins) return 1;
    return nodes[i].infinite ? LevelLimit : int(nodes[i].prices.costs.size());
}
bool TowerTree::visible(int i,int branch) const
{
    return nodes[i].branch==branch || (branch>=0 && isRoot(i));
}

bool TowerTree::read(const rapidjson::Value& entries)
{
    if (!entries.IsArray() || entries.Size()<Builtins || entries.Size()>68) return false;
    TowerTree next;
    std::set<std::string> seen;
    for(const auto& v:entries.GetArray())
    {
        std::string key;
        if (!v.IsObject() || !text(v,"id",key,64) || !seen.insert(key).second) return false;
        int i=next.index(key);
        if(i<0) { i=int(next.nodes.size()); next.nodes.emplace_back(); }
        auto& n=next.nodes[i];
        n.id=key;
        if (!v.HasMember("treeRow") || !number(v,"treeRow",n.row,layout::machineRows-1) ||
            !v.HasMember("treeX") || !v["treeX"].IsNumber() ||
            !text(v,"name",n.name,12) || !text(v,"description",n.description,120) ||
            !text(v,"lockedDescription",n.lockedDescription,120) || !text(v,"icon",n.icon,64) ||
            (!n.icon.empty() && !identifier(n.icon)) || !text(v,"lore",n.lore,100) ||
            !number(v,"unlockStage",n.unlockStage,99999) || !number(v,"initialLevel",n.initialLevel,LevelLimit) ||
            !v.HasMember("prerequisites") || !v["prerequisites"].IsArray() ||
            !v.HasMember("any") || !v["any"].IsBool()) return false;
        n.any=v["any"].GetBool();
        n.x=v["treeX"].GetFloat();
        if (i>=Builtins && !readExtra(v,n)) return false;
        if (i<Builtins && (v.HasMember("track") || v.HasMember("effects") ||
            v.HasMember("costs") || (i>=Roots && n.initialLevel))) return false;
        n.prerequisites.clear();
    }
    if (seen.size()!=next.nodes.size()) return false;
    for(const auto& v:entries.GetArray())
    {
        auto& n=next.nodes[next.index(v["id"].GetString())];
        for(const auto& req:v["prerequisites"].GetArray())
        {
            int level=0;
            std::string id;
            if(!req.IsObject() || !text(req,"id",id,64) || !number(req,"level",level,LevelLimit)) return false;
            n.prerequisites.push_back({next.index(id),level});
        }
    }
    if (!next.valid()) return false;
    *this=std::move(next);
    return true;
}

bool TowerTree::valid() const
{
    std::set<std::string> setters;
    for(int i=0;i<int(nodes.size());++i)
    {
        const auto& n=nodes[i];
        for(const auto& effect:n.effects)
            if(effect.operation=="set" && !setters.insert(effect.attribute).second) return false;
        if(n.row<0 || n.row>=(n.branch<0 ? layout::machineRows : 4) || n.x<.12f || n.x>.88f || n.initialLevel>cap(i) ||
            (n.branch>=0 && (isRoot(i)!=(n.row==0)))) return false;
        for(int j=0;j<i;++j)
            if(nodes[j].row==n.row && (visible(j,n.branch) || visible(i,nodes[j].branch)) &&
                std::abs(nodes[j].x-n.x)<.21f-1e-6f) return false;
        std::set<int> parents;
        for(auto req:n.prerequisites)
        {
            if(req.index<0 || req.index>=int(nodes.size()) || !parents.insert(req.index).second ||
                nodes[req.index].branch!=n.branch || nodes[req.index].row>=n.row ||
                req.level<1 || req.level>cap(req.index)) return false;
        }
        if(i==Whole && !parents.empty()) return false;
        if(n.branch>=0 && !isRoot(i) && parents.empty()) return false;
    }
    return true;
}

double TowerEffect::at(int level) const
{
    if(level<=0 || values.empty()) return 0;
    if(level<=int(values.size())) return values[level-1];
    return extendEffect(values.back(),level-int(values.size()),increment,growth=="exponential");
}
int TowerGrowth::level(const TowerTree& tree,int i) const
{
    const auto found=levels.find(tree.nodes[i].id);
    return found==levels.end() ? 0 : std::min(found->second,tree.cap(i));
}
void TowerGrowth::initialize(const MachineTuning& machine,const OathTuning& oath)
{
    _machine=machine;
    _oath=oath;
}
void TowerGrowth::apply(const TowerTree& tree,MachineTuning& machine,OathTuning& oath) const
{
    if(tree.nodes.size()==TowerTree::Builtins) return;
    machine=_machine;
    oath=_oath;
    std::map<std::string,EffectTotal> sums;
    for(int i=TowerTree::Builtins;i<int(tree.nodes.size());++i)
    {
        const int rank=level(tree,i);
        if(!rank) continue;
        for(const auto& effect:tree.nodes[i].effects) sums[effect.attribute].apply(effect.operation,effect.at(rank));
    }
    auto add=[&](const char* key,auto& target,double low,double high){
        auto it=sums.find(key);
        if(it!=sums.end()) target=it->second.value(target,low,high);
    };
#define OATH_ROW(...)
#define OATH_FLOAT(key,lo,hi,...) add(#key,config.key,lo,hi);
#define OATH_INT OATH_FLOAT
    {
        auto& config=machine;
#include "Oath/MachineTuning.def"
    }
    {
        auto& config=oath;
#include "Oath/OathTuning.def"
    }
#undef OATH_INT
#undef OATH_FLOAT
#undef OATH_ROW
}
}

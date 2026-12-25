#include "Oath/OathRules.h"
#include "rapidjson/document.h"

namespace oath
{
namespace
{
bool readAmount(const rapidjson::Value& object,const char* key,int& value,int max=1000000)
{
    if (!object.HasMember(key) || !object[key].IsUint() || object[key].GetUint()>unsigned(max)) return false;
    value=object[key].GetInt();
    return true;
}

bool readTable(const rapidjson::Value& parent,const char* key,CostTable& out,int count)
{
    if (!parent.HasMember(key) || !parent[key].IsObject()) return false;
    const auto& o=parent[key];
    if (!o.HasMember("currency") || !o["currency"].IsString() ||
        !o.HasMember("costs") || !o["costs"].IsArray()) return false;
    if (o["currency"]=="coins") out.currency=Token::Coins;
    else if (o["currency"]=="crystals") out.currency=Token::Crystals;
    else if (o["currency"]=="faith") out.currency=Token::Faith;
    else return false;
    const auto& values=o["costs"];
    if (count ? values.Size()!=unsigned(count) : (values.Empty() || values.Size()>59)) return false;
    if (!count && !readAmount(o,"costIncrement",out.increment)) return false;
    out.costs.clear();
    for (const auto& v : values.GetArray())
    {
        if (!v.IsUint() || v.GetUint()>1000000) return false;
        out.costs.push_back(v.GetInt());
    }
    return o.MemberCount()==(count ? 2u : 3u);
}

bool readCosts(const rapidjson::Value& o,Costs& out)
{
    if (!o.IsObject() || o.MemberCount()!=9 ||
        !readTable(o,"promote",out.promote,6) || !readTable(o,"repair",out.repair,8) ||
        !readTable(o,"offer",out.offer,4) ||
        !readAmount(o,"mechanicalPercent",out.mechanicalPercent,100) ||
        !readAmount(o,"offerReduction",out.offerReduction) || !readAmount(o,"learnReduction",out.learnReduction) ||
        !readAmount(o,"prayerGain",out.prayerGain) || !out.prayerGain ||
        !o.HasMember("improve") || !o["improve"].IsObject() || o["improve"].MemberCount()!=PartCount ||
        !o.HasMember("learn") || !o["learn"].IsObject() || o["learn"].MemberCount()!=BRANCHES) return false;
    for(int i=0;i<PartCount;++i)
        if(!readTable(o["improve"],PART_KEYS[i],out.improve[i],0)) return false;
    for(int i=0;i<BRANCHES;++i)
        if(!readTable(o["learn"],BRANCH_KEYS[i],out.learn[i],4)) return false;
    return true;
}

int bucket(uint32_t id, uint32_t salt)
{
    uint32_t h = id ^ salt;
    h = (h ^ (h >> 16)) * 0x7feb352dU;
    h = (h ^ (h >> 15)) * 0x846ca68bU;
    return (h ^ (h >> 16)) % 100;
}
int choose(int value, const std::array<int, 3>& weights)
{
    return value < weights[0] ? 0 : value < weights[0] + weights[1] ? 1 : 2;
}
}
bool Rollout::parse(const std::string& json)
{
    rapidjson::Document doc;
    doc.Parse(json.c_str());
    if (!doc.IsObject()) return false;
    auto integer = [&](const char* key, int lo, int hi, int& out) {
        if (!doc.HasMember(key) || !doc[key].IsInt()) return false;
        out = doc[key].GetInt();
        return out >= lo && out <= hi;
    };
    auto weights = [&](const char* key, std::array<int, 3>& out) {
        if (!doc.HasMember(key) || !doc[key].IsArray() || doc[key].Size() != 3) return false;
        for (unsigned i = 0; i < 3; ++i)
        {
            const auto& v = doc[key][i];
            if (!v.IsUint() || v.GetUint() > 100) return false;
            out[i] = v.GetInt();
        }
        return out[0] + out[1] + out[2] == 100;
    };
    int version;
    Rollout next;
    auto& r = next.economy;
    if (!integer("version", 1, 2, version) || !weights("worldWeights", next.worlds) ||
        !weights("ritualWeights", next.rituals) || !integer("autonomyPercent", 0, 100, next.autonomy) ||
        !integer("castingPercent", 0, 100, next.casting) || !integer("advancePercent", 1, 99, r.advancePercent) ||
        !integer("repeatPercent", 1, r.advancePercent, r.repeatPercent) ||
        !integer("deliveryInterval", 1, 50, r.deliveryInterval) ||
        !integer("protectedCoins", 0, 1000000, r.protectedCoins) ||
        !integer("raidCap", 0, 1000000, r.raidCap) ||
        !integer("offlineMinutes", 1, 480, r.offlineMinutes)) return false;
    if (version == 2 && (!doc.HasMember("costs") || !readCosts(doc["costs"],r.costs))) return false;
    if (version == 1 && doc.HasMember("costs")) return false;
    *this = next;
    return true;
}

Rules Rollout::resolve(uint32_t player) const
{
    Rules result = economy;
    result.world = static_cast<World>(choose(bucket(player, 101), worlds));
    result.ritual = static_cast<Ritual>(choose(bucket(player, 211), rituals));
    result.autonomy = bucket(player, 307) < autonomy;
    result.casting = bucket(player, 409) < casting;
    return result;
}
}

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

bool readSetting(const rapidjson::Value& v, int& out, int lo, int hi)
{
    if (!v.IsInt() || v.GetInt() < lo || v.GetInt() > hi) return false;
    out = v.GetInt();
    return true;
}
bool readSetting(const rapidjson::Value& v, float& out, double lo, double hi)
{
    if (!v.IsNumber() || v.GetDouble() < lo || v.GetDouble() > hi) return false;
    out = v.GetFloat();
    return true;
}
template<size_t N>
bool readSetting(const rapidjson::Value& v, std::array<int,N>& out, int lo, int hi)
{
    if (!v.IsArray() || v.Size() != N) return false;
    for (unsigned i = 0; i < N; ++i)
        if (!readSetting(v[i], out[i], lo, hi)) return false;
    return true;
}

template<typename T>
bool ordered(T a, T b) { return a <= b; }
template<size_t N>
bool ordered(const std::array<int,N>& low, const std::array<int,N>& high)
{
    for (size_t i = 0; i < N; ++i)
        if (low[i] > high[i]) return false;
    return true;
}

bool readTuning(const rapidjson::Value& values, MachineTuning& machine, OathTuning& oath)
{
    if (!values.IsObject()) return false;
    unsigned count = 0;
    // Missing keys use the historical defaults. Reject misspellings and duplicate keys.
    auto read = [&](const char* key, auto& target, auto lo, auto hi) {
        auto it = values.FindMember(key);
        if (it == values.MemberEnd()) return true;
        ++count;
        return readSetting(it->value, target, lo, hi);
    };
#define OATH_INT(key, lo, hi, ...) if (!read(#key, config.key, lo, hi)) return false;
#define OATH_FLOAT OATH_INT
#define OATH_ROW(key, n, lo, hi, ...) OATH_INT(key, lo, hi, n)
    {
        auto& config = machine;
#include "Oath/MachineTuning.def"
    }
    {
        auto& config = oath;
#include "Oath/OathTuning.def"
    }
#undef OATH_INT
#undef OATH_FLOAT
#undef OATH_ROW
#define OATH_LE(group, a, b, label) if (!ordered(group.a, group.b)) return false;
#include "Oath/TuningLimits.def"
#undef OATH_LE
    return count == values.MemberCount() &&
        std::is_sorted(machine.floorLevels.begin(), machine.floorLevels.end()) &&
        std::is_sorted(machine.levelCaps.begin(), machine.levelCaps.end());
}

bool readRollout(const rapidjson::Value& doc, Rollout& next)
{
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
    return weights("worldWeights", next.worlds) && weights("ritualWeights", next.rituals) &&
        readAmount(doc, "autonomyPercent", next.autonomy, 100) &&
        readAmount(doc, "castingPercent", next.casting, 100);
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
    int version;
    Rollout next;
    auto& r = next.economy;
    if (!integer("version", 1, 3, version)) return false;
    next.separateRelease = version == 3;
    if (!next.separateRelease && !readRollout(doc, next)) return false;
    if (next.separateRelease && (doc.HasMember("worldWeights") || doc.HasMember("ritualWeights") ||
        doc.HasMember("autonomyPercent") || doc.HasMember("castingPercent"))) return false;
    if (!integer("advancePercent", 1, 99, r.advancePercent) ||
        !integer("repeatPercent", 1, r.advancePercent, r.repeatPercent) ||
        !integer("deliveryInterval", 1, 50, r.deliveryInterval) ||
        !integer("protectedCoins", 0, 1000000, r.protectedCoins) ||
        !integer("raidCap", 0, 1000000, r.raidCap) ||
        !integer("offlineMinutes", 1, 480, r.offlineMinutes)) return false;
    if (doc.HasMember("regroupSeconds") && !integer("regroupSeconds", 0, 3600, r.regroupSeconds)) return false;
    if (doc.HasMember("returnNodeMinutes") && !integer("returnNodeMinutes", 0, 120, r.returnNodeMinutes)) return false;
    if (version >= 2 && (!doc.HasMember("costs") || !readCosts(doc["costs"],r.costs))) return false;
    if (version == 1 && doc.HasMember("costs")) return false;
    if (doc.HasMember("tree") && (version<3 || !r.tree.read(doc["tree"]))) return false;
    if (doc.HasMember("tuning") && (version == 1 || !readTuning(doc["tuning"], next.machine, r.tuning))) return false;
    *this = next;
    return true;
}

bool Rollout::parseRelease(const std::string& json)
{
    rapidjson::Document doc;
    doc.Parse(json.c_str());
    if (!separateRelease || !doc.IsObject() || !doc.HasMember("version") ||
        !doc["version"].IsInt() || doc["version"].GetInt() != 1 ||
        !doc.HasMember("oath") || !doc["oath"].IsObject() || doc["oath"].MemberCount() != 4) return false;
    auto next = *this;
    if (!readRollout(doc["oath"], next)) return false;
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

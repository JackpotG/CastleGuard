#include "Oath/OathProgress.h"
#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"
#include <algorithm>
#include <limits>

namespace oath
{
std::string Progress::encode() const
{
    rapidjson::StringBuffer buf;
    rapidjson::Writer<rapidjson::StringBuffer> w(buf);
    w.StartObject();
    auto field = [&](const char* key, int64_t v) { w.Key(key); w.Int64(v); };
    auto list = [&](const char* key, const auto& values) {
        w.Key(key); w.StartArray();
        for (int v : values) w.Int(v);
        w.EndArray();
    };
    field("v", 1); field("player", player); field("rolls", rolls); field("tier", machine.tier);
    list("levels", machine.levels); list("damage", machine.damage);
    field("faith", faith.points); field("prayers", faith.prayers); field("path", int(faith.path));
    field("offered", faith.offered); field("selected", faith.selected); list("tree", faith.tree);
    field("priority", int(orders.priority));
    field("cast", orders.cast); field("auto", orders.autoBow); field("reserve", orders.reserve);
    field("sacrifice", orders.sacrifice); field("order", int(trip.order));
    w.Key("level"); w.String(trip.level.c_str());
    field("start", trip.startMs); field("transit", trip.transit); field("trips", trip.trips);
    field("stop", int(report.stop)); field("stage", report.stage); field("wave", report.wave);
    field("wins", report.wins); field("wall", report.wall); field("shots", report.shots);
    field("hits", report.hits); field("gathered", report.gathered); field("costs", report.costs);
    field("delivered", report.delivered); field("lost", report.lost); field("raided", report.raided);
    field("earned", report.faith);
    field("unread", journal.pending());
    w.Key("returns"); w.StartArray();
    for (const auto& r : journal.entries())
    {
        w.StartObject();
        field("at", r.returnedAt); field("stop", int(r.stop)); field("stage", r.stage);
        field("wins", r.wins); field("delivered", r.delivered); field("raided", r.raided);
        field("transit", r.transit); field("costs", r.costs); field("lost", r.lost);
        field("crystals", r.crystals); field("xp", r.experience); field("faith", r.faith);
        w.EndObject();
    }
    w.EndArray();
    w.EndObject();
    return buf.GetString();
}

void Progress::restore(const std::string& text)
{
    *this = {};
    rapidjson::Document doc;
    doc.Parse(text.c_str());
    if (!doc.IsObject()) return;
    auto number = [&](const char* k, int hi = std::numeric_limits<int>::max(), int fallback = 0) {
        return doc.HasMember(k) && doc[k].IsUint() && doc[k].GetUint() <= unsigned(hi) ? doc[k].GetInt() : fallback;
    };
    if (number("v") != 1 || !doc.HasMember("player") || !doc["player"].IsUint()) return;
    player = doc["player"].GetUint();
    if (doc.HasMember("rolls") && doc["rolls"].IsUint()) rolls = doc["rolls"].GetUint();
    auto item = [&](const char* k, unsigned i, unsigned hi) {
        if (!doc.HasMember(k) || !doc[k].IsArray() || i >= doc[k].Size()) return 0;
        const auto& v = doc[k][i];
        return v.IsUint() && v.GetUint() <= hi ? v.GetInt() : 0;
    };
    while (machine.tier < number("tier", 6)) machine.promote();
    for (int i = 0; i < PartCount; ++i)
        if (machine.levels[i])
        {
            machine.levels[i] = std::max(machine.levels[i], item("levels", i, machine.cap()));
            machine.damage[i] = item("damage", i, 80);
        }
    faith.points = number("faith"); faith.prayers = number("prayers", 10);
    faith.path = Path(number("path", 2)); faith.offered = number("offered", 15);
    faith.selected = number("selected", 3);
    for (int i = 0; i < BRANCHES; ++i)
    {
        const int v = item("tree", i, 15);
        if ((faith.offered & (1 << i)) && (v & 1)) faith.tree[i] = v & 6 ? v : 1;
    }
    orders.priority = Policy(number("priority", int(Policy::Count) - 1));
    orders.autoBow = number("auto", 1); orders.cast = number("cast", 1);
    orders.reserve = number("reserve", 75, 25); orders.sacrifice = number("sacrifice", 1);
    if (doc.HasMember("level") && doc["level"].IsString() && validCampaignId(doc["level"].GetString()) &&
        doc.HasMember("start") && doc["start"].IsInt64())
    {
        trip.order = Order(number("order", 2)); trip.level = doc["level"].GetString();
        trip.startMs = doc["start"].GetInt64(); trip.trips = number("trips", 50);
        trip.transit = number("transit");
        if (!trip.active()) trip = {};
    }
    report.stop = Stop(number("stop", int(Stop::Story))); report.stage = number("stage");
    report.wave = number("wave"); report.wins = number("wins"); report.wall = number("wall", 100);
    report.shots = number("shots"); report.hits = number("hits"); report.gathered = number("gathered");
    report.costs = number("costs"); report.delivered = number("delivered"); report.lost = number("lost");
    report.raided = number("raided"); report.faith = number("earned");
    if (doc.HasMember("returns") && doc["returns"].IsArray())
    {
        std::vector<OfflineReceipt> entries;
        for (const auto& row : doc["returns"].GetArray())
        {
            if (entries.size() == OfflineJournal::capacity) break;
            if (!row.IsObject() || !row.HasMember("at") || !row["at"].IsInt64() ||
                row["at"].GetInt64() <= 0 || row["at"].GetInt64() > 253402300799999LL) continue;
            auto read = [&](const char* key) {
                return row.HasMember(key) && row[key].IsInt() ? std::max(0, row[key].GetInt()) : 0;
            };
            if (!read("stage") || read("stop") > int(Stop::Story)) continue;
            entries.push_back({row["at"].GetInt64(), Stop(read("stop")), read("stage"), read("wins"),
                read("delivered"), read("raided"), read("transit"), read("costs"), read("lost"),
                read("crystals"), read("xp"), read("faith")});
        }
        journal.restore(std::move(entries), number("unread", 1));
    }
}
}

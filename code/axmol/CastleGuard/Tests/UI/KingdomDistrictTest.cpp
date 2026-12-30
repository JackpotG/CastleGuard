#include "doctest/doctest.h"
#include "rapidjson/document.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <utility>

namespace
{
rapidjson::Document loadDistrictData(const char* file)
{
    auto dir = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path() / "Content/kingdom";
    std::ifstream stream(dir / file);
    const std::string data{std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
    rapidjson::Document result;
    result.Parse(data.c_str());
    return result;
}
}  // namespace

TEST_CASE("city objects and night occlusion use the same footing order, windows originate at homes")
{
    auto atlas = loadDistrictData("layers.json");
    auto layout = loadDistrictData("district.json");
    REQUIRE(atlas.IsObject());
    REQUIRE(layout.IsObject());
    REQUIRE(layout.HasMember("pieces"));
    REQUIRE(layout.HasMember("windows"));
    REQUIRE(layout.HasMember("doors"));
    REQUIRE(layout["doors"].IsArray());
    REQUIRE(layout["pieces"].IsArray());
    REQUIRE(layout["windows"].IsArray());
    for (const auto* frame : {"town", "night", "workshop", "clocktower", "archive", "town-ground", "town-vigil",
                              "home-horizon", "home-moonlight", "home-seal", "home-inscription"})
        CHECK(atlas.HasMember(frame));

    std::map<std::string, int> counts;
    float lastY = 0;
    size_t homes = 0;
    for (const auto& row : layout["pieces"].GetArray())
    {
        REQUIRE(row.IsArray());
        REQUIRE_EQ(row.Size(), 4);
        REQUIRE(row[0].IsString());
        const std::string key = row[0].GetString();
        CAPTURE(key);
        CHECK(atlas.HasMember(key.c_str()));
        const float x = row[1].GetFloat(), y = row[2].GetFloat(), scale = row[3].GetFloat();
        CHECK(y >= lastY);
        CHECK(scale > 0);
        lastY = y;
        ++counts[key];
        if (key.find("stall-") != 0 && key.find("cottage-") != 0) continue;
        ++homes;
        int matches = 0;
        for (const auto& point : layout["windows"].GetArray())
        {
            REQUIRE(point.IsArray());
            REQUIRE_EQ(point.Size(), 2);
            const float u = point[0].GetFloat(), v = point[1].GetFloat();
            if (u >= x - 18 * scale && u <= x + 18 * scale && v > y - 98 * scale && v < y - 66 * scale)
                ++matches;
        }
        CHECK_EQ(matches, 1);
    }
    // 每个住户、铺面与地标都只有一道门。落脚点必须在对应立面下方。
    CHECK(layout["doors"].Size() == homes + 3);
    for (const auto& door : layout["doors"].GetArray())
    {
        REQUIRE(door.IsArray());
        REQUIRE(door.Size() == 3);
        REQUIRE(door[2].IsString());
        const std::string kind = door[2].GetString();
        const bool home = kind == "stall" || kind == "cottage";
        int found = 0;
        for (const auto& row : layout["pieces"].GetArray())
        {
            const std::string key = row[0].GetString();
            if (home ? key.find(kind + "-") != 0 : key != kind) continue;
            const float dx = door[0].GetFloat() - row[1].GetFloat();
            if (door[1].GetFloat() == row[2].GetFloat() + (home ? 1 : 6) &&
                std::abs(dx) <= (home ? 10 * row[3].GetFloat() : 30.f)) ++found;
        }
        CHECK(found == 1);
    }
    CHECK(homes > 0);
    CHECK_EQ(homes, layout["windows"].Size());
    for (const auto* marker : {"workshop-court", "clocktower-court", "archive-court", "fountain"})
        CHECK_EQ(counts[marker], 1);
}

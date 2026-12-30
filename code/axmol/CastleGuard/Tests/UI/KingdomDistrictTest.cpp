#include "UI/CityFountain.h"
#include "UI/CityCanal.h"
#include "UI/SceneryWind.h"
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

TEST_CASE("canal currents stay between the quay and bridge and fade at their upstream seam")
{
    for (int i = 0; i < 124; ++i)
    {
        CAPTURE(i);
        float previous = 0;
        int wraps = 0;
        bool clear = true, fades = true;
        for (int tick = 0; tick <= 60 * 30; ++tick)
        {
            const auto r = CityCanal::current(i, tick / 30.f);
            const float u = r.x - (i%2 ? 440 : 0);
            clear &= u - r.width * .5f > 0 && u + r.width * .5f < 280 && r.y > 924 && r.y < 970;
            if (u < previous)
            {
                ++wraps;
                fades &= r.opacity < 16;
            }
            previous = u;
        }
        CHECK(clear);
        CHECK(fades);
        CHECK_GE(wraps, 2);
    }
    const auto travel = [](int i) {
        return CityCanal::current(i, .1f).x - CityCanal::current(i, 0).x;
    };
    CHECK_GT(travel(4), travel(0));
}

TEST_CASE("wind fixes roots and seams, delays high branches and varies across the map")
{
    bool moving = false, delayed = false, different = false;
    for (int tick = 0; tick < 360; ++tick)
    {
        const float t = tick / 30.f;
        const float tip = SceneryWind::sway(t, 0, 1);
        CHECK_EQ(SceneryWind::sway(t, 0, .2f), 0);
        CHECK_EQ(SceneryWind::wave(t, 0, 0), 0);
        CHECK_LT(std::abs(tip), 5.4f);
        CHECK_LT(std::abs(SceneryWind::wave(t, 0, 1)), 9.f);
        moving |= std::abs(tip) > 3 && std::abs(SceneryWind::wave(t, 0, 1)) > 2;
        delayed |= tip * SceneryWind::sway(t, 0, .55f) < 0;
        different |= tip * SceneryWind::sway(t, -1, 1) < -1;
    }
    CHECK(moving);
    CHECK(delayed);
    CHECK(different);
}

TEST_CASE("scenery sprites share a texture, with lilies placed on open water and forest confined to the margins")
{
    auto atlas = loadDistrictData("layers.json");
    auto layout = loadDistrictData("district.json");
    REQUIRE(atlas.IsObject());
    REQUIRE(layout.HasMember("floating"));
    REQUIRE(layout["floating"].IsArray());
    REQUIRE_FALSE(layout["floating"].Empty());
    for (const auto& lily : layout["floating"].GetArray())
    {
        REQUIRE_EQ(lily.Size(), 3);
        REQUIRE(atlas.HasMember(lily[0].GetString()));
        const float x = lily[1].GetFloat(), y = lily[2].GetFloat();
        CHECK((x < 264 || x > 456));
        CHECK(y > 932);
        CHECK(y < 963);
    }
    for (const auto* key : {"pennant","street-pole","flag-pole","wind-leaf","canal-wake","canal-ripple",
                            "hearth-smoke","lantern-glow","forest-floor-0","forest-floor-600",
                            "field-pole-144","field-pole-576","field-pole-96","field-pole-624"})
    {
        REQUIRE(atlas.HasMember(key));
        CHECK_EQ(std::string(atlas[key][0].GetString()), "district");
    }
    for (int i = 0; i < 10; ++i)
    {
        const auto key = "forest-spray-" + std::to_string(i);
        REQUIRE(atlas.HasMember(key.c_str()));
        const auto& row = atlas[key.c_str()];
        const float x = -row[5].GetFloat(), w = row[3].GetFloat();
        CHECK((x + w <= 120 || x >= 600));
    }
}

TEST_CASE("fountain water stays in the pool while the light opens gently above it")
{
    const auto atlas = loadDistrictData("layers.json");
    REQUIRE(atlas.IsObject());
    for (const auto* track : {&CityFountain::water, &CityFountain::light})
    {
        const auto& cycle = *track;
        CAPTURE(cycle.prefix);
        CHECK_EQ(cycle.frameAt(0), 0);
        CHECK_EQ(cycle.frameAt(cycle.seconds), 0);
        for (int i = 0; i < cycle.frames; ++i)
        {
            const float t = (i + .5f) * cycle.seconds / cycle.frames;
            CHECK_EQ(cycle.frameAt(t), i);
            CHECK_EQ(cycle.frameAt(t + 2 * cycle.seconds), i);
            const auto key = cycle.prefix + std::to_string(i);
            REQUIRE(atlas.HasMember(key.c_str()));
            const auto& row = atlas[key.c_str()];
            REQUIRE(row.IsArray());
            REQUIRE_EQ(row.Size(), 8u);
            const float density = row[7].GetFloat();
            // 落水不出水面（半宽 72），光幕上缘只张开到石沿附近（半宽 81）。
            for (float extent : {row[5].GetFloat(), row[3].GetFloat() - row[5].GetFloat()})
            {
                const float reach = extent / density;
                if (track == &CityFountain::water) CHECK_LE(reach, 72.f);
                else
                {
                    CHECK_GT(reach, 76.f);
                    CHECK_LE(reach, 84.f);
                }
            }
            CHECK_GE((row[6].GetFloat() - row[4].GetFloat()) / density, 36.f);
        }
        CHECK_FALSE(atlas.HasMember((cycle.prefix + std::to_string(cycle.frames)).c_str()));
    }
    CHECK_NE(CityFountain::light.frameAt(CityFountain::water.seconds), 0);
}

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

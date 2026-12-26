#include "Battle/RunBuff.h"
#include "Oath/OathCosts.h"
#include "UI/GrowthLore.h"
#include "UI/Epigraph.h"
#include "doctest/doctest.h"
#include "rapidjson/document.h"

#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

namespace
{
std::string readConfig(const char* name)
{
    std::ifstream input(std::filesystem::path(__FILE__).parent_path().parent_path().parent_path() / "Content/config" / name);
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}
}

TEST_SUITE("Growth lore")
{
    TEST_CASE("the shipped workshop, skills, endless choices and tower have distinct captions")
    {
        const auto workshop = readConfig("upgrades.json");
        GrowthLore lore(workshop, readConfig("oath.json"));
        std::set<std::string> seen;
        const auto check = [&seen](const std::string& text) {
            CAPTURE(text);
            CHECK_FALSE(text.empty());
            CHECK(text.find("「") == std::string::npos);
            CHECK(text.find("」") == std::string::npos);
            CHECK(seen.insert(text).second);
        };
        rapidjson::Document data;
        data.Parse(workshop.c_str());
        REQUIRE(data.IsObject());
        for (const std::string group : {"upgrades", "skills"})
        {
            REQUIRE(data.HasMember(group.c_str()));
            for (const auto& item : data[group.c_str()].GetArray())
            {
                const char* id = item["id"].GetString();
                CAPTURE(group);
                CAPTURE(id);
                check(lore.workshop(id, group == "skills"));
            }
        }
        for (size_t i = 0; i < RunBuffModel::BUFF_COUNT; ++i)
            check(lore.buff(RunBuffModel::definition(static_cast<RunBuffId>(i)).key));
        CHECK(lore.tier(0) == lore.tier(1));
        for (int t = 1; t <= 6; ++t) check(lore.tier(t));
        for (int p = 0; p < oath::PartCount; ++p) check(lore.part(p));
        for (int b = 0; b < oath::BRANCHES; ++b)
            for (int n = 0; n < 4; ++n) check(lore.miracle(b, n));
        check(lore.prayer());
        CHECK(seen.size() == 66);
    }

    TEST_CASE("stable keys survive reordering and keep the two fireballs separate")
    {
        GrowthLore lore(R"({"upgrades":[{"id":"ice"},{"id":"fireball","lore":"日落"}],
                             "skills":[{"id":"fireball","lore":"草火"}],"runBuffLore":{"critical":"盔缝"}})",
                        R"({"lore":{"part.winch":"绞盘","miracle.return.2":"来信","tier.1":"木匠"}})");
        CHECK(lore.workshop("fireball", false) == "日落");
        CHECK(lore.workshop("fireball", true) == "草火");
        CHECK(lore.workshop("ice", false).empty());
        CHECK(lore.buff("critical") == "盔缝");
        CHECK(lore.part(oath::Winch) == "绞盘");
        CHECK(lore.miracle(3, 2) == "来信");
        CHECK(lore.tier(0) == "木匠");
    }

    TEST_CASE("margin notes keep the original voice and inner punctuation")
    {
        CHECK(Epigraph::plain("  「雨停了。灯还亮着。」 ") == "雨停了。灯还亮着");
        CHECK(Epigraph::plain("「金光碎了。城头有人喊，别松弦！」") == "金光碎了。城头有人喊，别松弦！");
        CHECK(Epigraph::plain("是谁？") == "是谁？");
        CHECK(Epigraph::plain("「」").empty());
        CHECK(Epigraph::plain("   ").empty());
    }

    TEST_CASE("old configs, blank text and invalid fields never leave dangling quotes")
    {
        GrowthLore old(R"({"upgrades":[{"id":"fireball"}]})", "invalid json");
        CHECK(old.workshop("fireball", false).empty());
        CHECK(old.prayer().empty());
        GrowthLore invalid(R"({"skills":[{},null,{"id":"fireball","lore":88}],"runBuffLore":{"x":"\n"}})",
                           R"({"lore":{"prayer":"  ","tier.1":"A\u0000B","part.lens":"一行\r下一行"}})");
        CHECK(invalid.workshop("fireball", true).empty());
        CHECK(invalid.buff("x").empty());
        CHECK(invalid.prayer().empty());
        CHECK(invalid.tier(0).empty());
        CHECK(invalid.part(oath::Lens).empty());
        CHECK(invalid.part(-1).empty());
        CHECK(invalid.part(oath::PartCount).empty());
        CHECK(invalid.miracle(-1, 0).empty());
        CHECK(invalid.miracle(0, 4).empty());
    }
}

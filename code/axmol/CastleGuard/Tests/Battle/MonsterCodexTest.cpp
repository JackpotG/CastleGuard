#include "Battle/MonsterCatalog.h"
#include "Battle/MonsterCodex.h"

#include "doctest/doctest.h"
#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>

namespace
{
std::string productionConfig()
{
    const auto path = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path() /
                      "Content/config/monsters.json";
    std::ifstream input(path);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

std::string toJson(const rapidjson::Document& document)
{
    rapidjson::StringBuffer output;
    rapidjson::Writer<rapidjson::StringBuffer> writer(output);
    document.Accept(writer);
    return output.GetString();
}

rapidjson::Document parsed()
{
    rapidjson::Document document;
    document.Parse(productionConfig().c_str());
    REQUIRE_FALSE(document.HasParseError());
    return document;
}

rapidjson::Value& codexOf(rapidjson::Document& document, const char* id)
{
    return document["monsters"][id]["codex"];
}

constexpr std::size_t kTypes = static_cast<std::size_t>(MonsterType::Count);
}  // namespace

TEST_SUITE("MonsterCodex")
{
    TEST_CASE("built-in defaults are exactly the production monsters.json codex")
    {
        MonsterCodex defaults;
        MonsterCodex loaded;
        std::string error;
        REQUIRE_MESSAGE(loaded.loadFromJson(productionConfig(), &error), error);
        for (std::size_t i = 0; i < kTypes; ++i)
        {
            const auto type = static_cast<MonsterType>(i);
            CAPTURE(monsterTypeId(type));
            CHECK_FALSE(loaded.entry(type).name.empty());
            CHECK_EQ(loaded.entry(type).name, defaults.entry(type).name);
            CHECK_EQ(loaded.entry(type).tactic, defaults.entry(type).tactic);
            CHECK_EQ(loaded.entry(type).note, defaults.entry(type).note);
            // 奖励数值后期统一安排，生产配表先全部为 0，不改变现有经济。
            CHECK_EQ(loaded.entry(type).reward.coins, 0);
            CHECK_EQ(loaded.entry(type).reward.crystals, 0);
            CHECK_FALSE(loaded.entry(type).reward.any());
        }
    }

    TEST_CASE("monsterEntry reads the shared codex and keeps the old fallback for an unknown type")
    {
        auto& shared = MonsterCodex::shared();
        const auto before = shared;
        std::string error;
        auto document = parsed();
        codexOf(document, "buckler")["name"].SetString("木盾卫兵", document.GetAllocator());
        REQUIRE_MESSAGE(shared.loadFromJson(toJson(document), &error), error);
        CHECK_EQ(std::string_view(monsterEntry(MonsterType::Buckler).name), "木盾卫兵");
        CHECK_EQ(std::string_view(monsterEntry(MonsterType::Count).name), "待考");
        CHECK_EQ(std::string_view(monsterEntry(MonsterType::Count).tactic), "");
        shared = before;  // 其他用例读取同一份共享数据
    }

    TEST_CASE("an old table without codex keeps the defaults, and a rewarded one is read")
    {
        auto document = parsed();
        for (std::size_t i = 0; i < kTypes; ++i)
            document["monsters"][std::string(monsterTypeId(static_cast<MonsterType>(i))).c_str()].RemoveMember("codex");
        MonsterCodex codex;
        std::string error;
        REQUIRE_MESSAGE(codex.loadFromJson(toJson(document), &error), error);
        CHECK_EQ(codex.entry(MonsterType::Boss).name, MonsterCodex().entry(MonsterType::Boss).name);

        auto rewarded = parsed();
        auto& reward = codexOf(rewarded, "ghost")["reward"];
        reward["coins"].SetInt(12);
        reward["crystals"].SetInt(MonsterCodex::REWARD_LIMIT);
        REQUIRE_MESSAGE(codex.loadFromJson(toJson(rewarded), &error), error);
        CHECK_EQ(codex.entry(MonsterType::Ghost).reward.coins, 12);
        CHECK_EQ(codex.entry(MonsterType::Ghost).reward.crystals, MonsterCodex::REWARD_LIMIT);
        CHECK(codex.entry(MonsterType::Ghost).reward.any());
        CHECK_FALSE(codex.entry(MonsterType::Normal).reward.any());
    }

    TEST_CASE("a codex without reward reads as zero")
    {
        auto document = parsed();
        codexOf(document, "fast").RemoveMember("reward");
        MonsterCodex codex;
        std::string error;
        REQUIRE_MESSAGE(codex.loadFromJson(toJson(document), &error), error);
        CHECK_FALSE(codex.entry(MonsterType::Fast).reward.any());
    }

    TEST_CASE("text and reward limits accept the edges and refuse values just outside")
    {
        const std::string wide(MonsterCodex::NAME_LIMIT * 3, 'x');  // 按字符计，ASCII 一个字节一个字符
        const std::string longName = wide.substr(0, MonsterCodex::NAME_LIMIT);
        const auto attempt = [&](const auto& edit) {
            auto document = parsed();
            edit(document);
            MonsterCodex codex;
            std::string error;
            const bool ok = codex.loadFromJson(toJson(document), &error);
            if (!ok) CHECK_FALSE(error.empty());
            return ok;
        };
        const auto setText = [&](const char* field, const std::string& text) {
            return [=](rapidjson::Document& document) {
                codexOf(document, "normal")[field].SetString(text.c_str(), document.GetAllocator());
            };
        };
        CHECK(attempt(setText("name", longName)));
        CHECK_FALSE(attempt(setText("name", longName + "x")));
        CHECK(attempt(setText("name", "龙龙龙龙龙龙龙龙龙龙")));  // 十个汉字是三十个字节，仍在上限内
        CHECK_FALSE(attempt(setText("name", "龙龙龙龙龙龙龙龙龙龙龙")));
        CHECK_FALSE(attempt(setText("name", "")));
        CHECK_FALSE(attempt(setText("name", " 怪")));
        CHECK_FALSE(attempt(setText("tactic", "")));
        CHECK_FALSE(attempt(setText("note", "第一行\n第二行")));
        CHECK(attempt(setText("tactic", std::string(MonsterCodex::LINE_LIMIT, 'x'))));
        CHECK_FALSE(attempt(setText("tactic", std::string(MonsterCodex::LINE_LIMIT + 1, 'x'))));
        const auto setReward = [&](const char* field, int value) {
            return [=](rapidjson::Document& document) { codexOf(document, "normal")["reward"][field].SetInt(value); };
        };
        CHECK(attempt(setReward("coins", 0)));
        CHECK(attempt(setReward("crystals", MonsterCodex::REWARD_LIMIT)));
        CHECK_FALSE(attempt(setReward("coins", -1)));
        CHECK_FALSE(attempt(setReward("crystals", MonsterCodex::REWARD_LIMIT + 1)));
    }

    TEST_CASE("misspelled, missing or extra fields are refused instead of silently defaulted")
    {
        const auto attempt = [&](const auto& edit) {
            auto document = parsed();
            edit(document);
            MonsterCodex codex;
            return codex.loadFromJson(toJson(document));
        };
        CHECK_FALSE(attempt([](rapidjson::Document& d) { codexOf(d, "normal").RemoveMember("name"); }));
        CHECK_FALSE(attempt([](rapidjson::Document& d) { codexOf(d, "normal").RemoveMember("tactic"); }));
        CHECK_FALSE(attempt([](rapidjson::Document& d) { codexOf(d, "normal").RemoveMember("note"); }));
        CHECK_FALSE(attempt([](rapidjson::Document& d) {
            codexOf(d, "normal").AddMember("title", "x", d.GetAllocator());
        }));
        CHECK_FALSE(attempt([](rapidjson::Document& d) { codexOf(d, "normal")["name"].SetInt(3); }));
        CHECK_FALSE(attempt([](rapidjson::Document& d) { codexOf(d, "normal")["reward"].RemoveMember("crystals"); }));
        CHECK_FALSE(attempt([](rapidjson::Document& d) {
            codexOf(d, "normal")["reward"].AddMember("gems", 1, d.GetAllocator());
        }));
        CHECK_FALSE(attempt([](rapidjson::Document& d) { codexOf(d, "normal")["reward"]["coins"].SetDouble(1.5); }));
        CHECK_FALSE(attempt([](rapidjson::Document& d) { codexOf(d, "normal").SetString("text"); }));
    }

    TEST_CASE("a damaged config is refused whole and leaves the previous values alone")
    {
        MonsterCodex codex;
        auto custom = parsed();
        codexOf(custom, "normal")["name"].SetString("新名字", custom.GetAllocator());
        std::string error;
        REQUIRE_MESSAGE(codex.loadFromJson(toJson(custom), &error), error);
        auto broken = parsed();
        codexOf(broken, "normal")["name"].SetString("另一个", broken.GetAllocator());
        codexOf(broken, "boss")["tactic"].SetString("", broken.GetAllocator());
        CHECK_FALSE(codex.loadFromJson(toJson(broken), &error));
        CHECK_FALSE(error.empty());
        CHECK_EQ(codex.entry(MonsterType::Normal).name, "新名字");
        CHECK_FALSE(codex.loadFromJson("", &error));
        CHECK_FALSE(codex.loadFromJson("[]", &error));
        CHECK_FALSE(codex.loadFromJson("{\"monsters\": 3}", &error));
        CHECK_EQ(codex.entry(MonsterType::Normal).name, "新名字");
    }
}

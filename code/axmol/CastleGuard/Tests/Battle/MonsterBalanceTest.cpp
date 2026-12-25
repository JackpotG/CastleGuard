#include "Battle/MonsterBalance.h"

#include "axmol.h"
#include "doctest/doctest.h"
#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

#include <filesystem>
#include <fstream>
#include <iterator>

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
}  // namespace

TEST_SUITE("MonsterBalance")
{
    TEST_CASE("every shipping monster has a reach, with true contact for normal and bomber")
    {
        MonsterBalance balance;
        REQUIRE(balance.loadFromJson(productionConfig()));
        for (size_t i = 0; i < MonsterBalance::TYPE_COUNT; ++i)
        {
            const auto& params = balance.parameters(static_cast<MonsterType>(i));
            REQUIRE(params.attackRange.has_value());
            CHECK(*params.attackRange >= 0);
        }
        CHECK_EQ(*balance.parameters(MonsterType::Normal).attackRange, 0);
        CHECK_EQ(*balance.parameters(MonsterType::Bomber).attackRange, 0);
        LevelConfig level;
        level.monsterOverrides[MonsterType::Ranged].attackRange = 0;
        CHECK_EQ(*balance.parametersForLevel(MonsterType::Ranged, &level).attackRange, 0);
        CHECK(*balance.parameters(MonsterType::Ranged).attackRange > 0);

        rapidjson::Document config;
        config.Parse(productionConfig().c_str());
        config["monsters"]["normal"]["attackRange"].SetFloat(-.1f);
        CHECK_FALSE(balance.loadFromJson(toJson(config)));
        config["monsters"]["normal"].RemoveMember("attackRange");
        REQUIRE(balance.loadFromJson(toJson(config)));
        CHECK_FALSE(balance.parameters(MonsterType::Normal).attackRange.has_value());
    }

    TEST_CASE("guardHits belongs to bucklers, is integral and survives a rejected reload")
    {
        MonsterBalance balance;
        rapidjson::Document config;
        config.Parse(productionConfig().c_str());
        auto& wood = config["monsters"]["buckler"];
        wood["guardHits"].SetInt(4);
        REQUIRE(balance.loadFromJson(toJson(config)));
        for (const int n : {0, 21})
        {
            wood["guardHits"].SetInt(n);
            CHECK_FALSE(balance.loadFromJson(toJson(config)));
        }
        wood["guardHits"].SetDouble(1.5);
        CHECK_FALSE(balance.loadFromJson(toJson(config)));
        wood.RemoveMember("guardHits");
        CHECK_FALSE(balance.loadFromJson(toJson(config)));
        wood.AddMember("guardHits", 3, config.GetAllocator());
        config["monsters"]["shield"].AddMember("guardHits", 3, config.GetAllocator());
        CHECK_FALSE(balance.loadFromJson(toJson(config)));
        CHECK_EQ(balance.parameters(MonsterType::Buckler).guardHits, 4);
        auto edited = balance.parameters(MonsterType::Buckler);
        edited.guardHits = 28;
        balance.setParameters(MonsterType::Buckler, edited);
        CHECK_EQ(balance.parameters(MonsterType::Buckler).guardHits, 20);
        balance.reset(MonsterType::Buckler);
        CHECK_EQ(balance.parameters(MonsterType::Buckler).guardHits, 4);
        CHECK_EQ(balance.parameters(MonsterType::Shield).guardHits, 0);
    }

    TEST_CASE("reflection config is optional, validated and reset with monster parameters")
    {
        MonsterBalance balance;
        REQUIRE(balance.loadFromJson(productionConfig()));
        CHECK_EQ(balance.parameters(MonsterType::Normal).abilities.reflection().flat, 0);
        rapidjson::Document config;
        config.Parse(productionConfig().c_str());
        auto& normal = config["monsters"]["normal"];
        auto& allocator = config.GetAllocator();
        normal.AddMember("reflectionFlat", 2, allocator);
        normal.AddMember("reflectionRatio", .5, allocator);
        normal.AddMember("reflectionIncomingRatio", .25, allocator);
        REQUIRE(balance.loadFromJson(toJson(config)));
        CHECK_EQ(balance.parameters(MonsterType::Normal).abilities.reflection().flat, 2);
        CHECK_EQ(balance.parameters(MonsterType::Normal).abilities.reflection().ratio, .5f);
        CHECK_EQ(balance.parameters(MonsterType::Normal).abilities.reflection().incomingRatio, .25f);
        auto changed = balance.parameters(MonsterType::Normal);
        changed.abilities.mountReflection({-1, 20, -3});
        balance.setParameters(MonsterType::Normal, changed);
        CHECK_EQ(balance.parameters(MonsterType::Normal).abilities.reflection().flat, 0);
        CHECK_EQ(balance.parameters(MonsterType::Normal).abilities.reflection().ratio, 10);
        balance.resetAll();
        CHECK_EQ(balance.parameters(MonsterType::Normal).abilities.reflection().flat, 2);
        normal["reflectionIncomingRatio"].SetDouble(-1);
        CHECK_FALSE(balance.loadFromJson(toJson(config)));
        CHECK_EQ(balance.parameters(MonsterType::Normal).abilities.reflection().incomingRatio, .25f);
    }

    TEST_CASE("ability attachments survive resets and can be removed independently of numeric values")
    {
        MonsterBalance balance;
        rapidjson::Document config;
        config.Parse(productionConfig().c_str());
        auto& normal = config["monsters"]["normal"];
        rapidjson::Document abilities;
        abilities.Parse(R"([{"id":"damage_reflection","flat":0,"ratio":0,"incomingRatio":0}])");
        normal.AddMember("abilities", rapidjson::Value(abilities, config.GetAllocator()), config.GetAllocator());
        REQUIRE(balance.loadFromJson(toJson(config)));
        CHECK(balance.parameters(MonsterType::Normal).abilities.hasReflection());
        auto parameters = balance.parameters(MonsterType::Normal);
        parameters.abilities.removeReflection();
        balance.setParameters(MonsterType::Normal, parameters);
        CHECK_FALSE(balance.parameters(MonsterType::Normal).abilities.hasReflection());
        balance.resetAll();
        CHECK(balance.parameters(MonsterType::Normal).abilities.hasReflection());
        normal["abilities"][0]["ratio"].SetDouble(11);
        CHECK_FALSE(balance.loadFromJson(toJson(config)));
        CHECK(balance.parameters(MonsterType::Normal).abilities.hasReflection());
        normal["abilities"].Clear();
        REQUIRE(balance.loadFromJson(toJson(config)));
        CHECK_FALSE(balance.parameters(MonsterType::Normal).abilities.hasReflection());
    }

    TEST_CASE("monster config is available through the game resource path")
    {
        MonsterBalance balance;
        const std::string config = ax::FileUtils::getInstance()->getStringFromFile("config/monsters.json");
        REQUIRE_FALSE(config.empty());
        CHECK(balance.loadFromJson(config));
    }

    TEST_CASE("production defaults cover every monster type")
    {
        MonsterBalance balance;
        std::string error;
        const bool loaded = balance.loadFromJson(productionConfig(), &error);
        INFO(error);
        REQUIRE(loaded);
        CHECK(error.empty());

        CHECK_EQ(MonsterBalance::TYPE_COUNT, 14);
        CHECK_EQ(balance.baseSpeed(), doctest::Approx(70.0f));
        CHECK_EQ(balance.baseBodyRadius(), doctest::Approx(15.0f));

        for (size_t i = 0; i < MonsterBalance::TYPE_COUNT; ++i)
        {
            const auto& value = balance.parameters(static_cast<MonsterType>(i));
            CHECK_GE(value.maxHp, 1);
            CHECK_GE(value.coinDrop, 1);
            CHECK_GT(value.speedMultiplier, 0.0f);
            CHECK_GT(value.bodyScale, 0.0f);
            CHECK_GE(value.actionPower, 0);
            CHECK_GT(value.actionInterval, 0.0f);
            CHECK_GE(value.stopRatioMax, value.stopRatioMin);
            CHECK_GE(value.knockbackFactor, 0.0f);
        }

        CHECK_EQ(balance.parameters(MonsterType::Boss).maxHp, 30);
        CHECK_EQ(balance.parameters(MonsterType::Normal).maxHp, doctest::Approx(2.0f));
        CHECK_LT(balance.parameters(MonsterType::Normal).coinDrop,
                 balance.parameters(MonsterType::Shield).coinDrop);
        CHECK_LT(balance.parameters(MonsterType::Shield).coinDrop,
                 balance.parameters(MonsterType::Boss).coinDrop);
        LevelConfig first, later;
        CHECK_EQ(balance.parametersForLevel(MonsterType::Normal, &first, 20).maxHp, 17);
        CHECK_EQ(balance.parametersForLevel(MonsterType::Normal, &later, 20).maxHp, 17);
        CHECK_EQ(balance.parametersForLevel(MonsterType::Boss, &first, 20).maxHp, 441);
        later.monsterOverrides[MonsterType::Boss].maxHp = 750;
        later.monsterOverrides[MonsterType::Boss].actionPower = 17;
        later.monsterOverrides[MonsterType::Boss].coinDrop = 32;
        later.monsterOverrides[MonsterType::Boss].speedMultiplier = 1.2f;
        later.monsterOverrides[MonsterType::Boss].knockbackFactor = 0.8f;
        const auto overridden = balance.parametersForLevel(MonsterType::Boss, &later, 20);
        CHECK_EQ(overridden.maxHp, 750);
        CHECK_EQ(overridden.actionPower, 17);
        CHECK_EQ(overridden.coinDrop, 32);
        CHECK_EQ(overridden.knockbackFactor, doctest::Approx(.8f));
        CHECK_EQ(balance.spawnSpeed(overridden, .5f), doctest::Approx(84.0f));
        CHECK_EQ(balance.parametersForLevel(MonsterType::Boss, &first, 20).maxHp, 441);
        CHECK_EQ(balance.parametersForLevel(MonsterType::Boss, nullptr, 20).maxHp, 600);
        CHECK_EQ(balance.parameters(MonsterType::Boss).knockbackFactor, doctest::Approx(0.20f));
        CHECK_EQ(balance.spawnSpeed(MonsterType::Normal, 0.5f), doctest::Approx(70.0f));
        CHECK_EQ(balance.spawnSpeed(MonsterType::Fast, 0.5f), doctest::Approx(126.0f));
        CHECK_EQ(balance.spawnSpeed(MonsterType::Normal, 0.0f, 72.0f), doctest::Approx(72.0f));
        CHECK_EQ(balance.spawnSpeed(MonsterType::Fast, 1.0f, 72.0f), doctest::Approx(72.0f));
        CHECK_EQ(balance.resolveKnockbackDistance(MonsterType::Boss, 40.0f),
                 doctest::Approx(8.0f));
        CHECK_EQ(balance.parameters(MonsterType::Bomber).actionPower, 15);
        CHECK_EQ(balance.parameters(MonsterType::Healer).actionPower, 1);
        CHECK_EQ(balance.parameters(MonsterType::Summoner).actionPower, 1);
    }

    TEST_CASE("debug edits are validated and can be reset")
    {
        MonsterBalance balance;
        REQUIRE(balance.loadFromJson(productionConfig()));
        MonsterParameters invalid{-10, -2.0f, 20.0f, -3, 0.0f, 0.80f, 0.20f, -5.0f, -4};

        balance.setBaseSpeed(900.0f);
        balance.setBaseBodyRadius(100.0f);
        balance.setParameters(MonsterType::Fast, invalid);
        const auto& sanitized = balance.parameters(MonsterType::Fast);
        CHECK_EQ(balance.baseSpeed(), doctest::Approx(500.0f));
        CHECK_EQ(balance.baseBodyRadius(), doctest::Approx(48.0f));
        CHECK_EQ(sanitized.maxHp, 1);
        CHECK_EQ(sanitized.coinDrop, 1);
        CHECK_EQ(sanitized.speedMultiplier, doctest::Approx(0.1f));
        CHECK_EQ(sanitized.bodyScale, doctest::Approx(5.0f));
        CHECK_EQ(sanitized.actionPower, 0);
        CHECK_EQ(sanitized.actionInterval, doctest::Approx(0.05f));
        CHECK_EQ(sanitized.stopRatioMin, doctest::Approx(0.80f));
        CHECK_EQ(sanitized.stopRatioMax, doctest::Approx(0.80f));
        CHECK_EQ(sanitized.knockbackFactor, doctest::Approx(0.0f));
        CHECK_EQ(balance.resolveKnockbackDistance(MonsterType::Fast, -100.0f),
                 doctest::Approx(0.0f));

        balance.reset(MonsterType::Fast);
        CHECK_EQ(balance.parameters(MonsterType::Fast).speedMultiplier, doctest::Approx(1.8f));
        CHECK_EQ(balance.baseSpeed(), doctest::Approx(500.0f));

        balance.resetAll();
        CHECK_EQ(balance.baseSpeed(), doctest::Approx(balance.defaultBaseSpeed()));
        CHECK_EQ(balance.baseBodyRadius(), doctest::Approx(balance.defaultBaseBodyRadius()));
        CHECK_EQ(balance.parameters(MonsterType::Fast).speedMultiplier, doctest::Approx(1.8f));
    }

    TEST_CASE("invalid config does not replace loaded monster values")
    {
        MonsterBalance balance;
        const std::string original = productionConfig();
        REQUIRE(balance.loadFromJson(original));
        rapidjson::Document document;
        document.Parse(original.c_str());
        REQUIRE(document.IsObject());
        document["monsters"]["fast"]["speedMultiplier"].SetFloat(-1.0f);

        std::string error;
        CHECK_FALSE(balance.loadFromJson(toJson(document), &error));
        CHECK(error.find("fast") != std::string::npos);
        CHECK_EQ(balance.spawnSpeed(MonsterType::Fast, 0.5f), doctest::Approx(126.0f));

        document.Parse(original.c_str());
        document["monsters"].RemoveMember("boss");
        CHECK_FALSE(balance.loadFromJson(toJson(document), &error));
        CHECK_EQ(balance.parameters(MonsterType::Boss).maxHp, doctest::Approx(30.0f));

        document.Parse(original.c_str());
        document["baseSpeed"].SetFloat(140.0f);
        REQUIRE(balance.loadFromJson(toJson(document), &error));
        CHECK_EQ(balance.spawnSpeed(MonsterType::Fast, 0.5f), doctest::Approx(252.0f));
        balance.setBaseSpeed(200.0f);
        balance.resetAll();
        CHECK_EQ(balance.baseSpeed(), doctest::Approx(140.0f));
    }
}

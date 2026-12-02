#include "Battle/CombatAbilities.h"
#include "doctest/doctest.h"

TEST_SUITE("DamageReflection")
{
    TEST_CASE("ability mount is explicit even with zero values and parsing is atomic")
    {
        CombatAbilities abilities;
        rapidjson::Document json;
        json.Parse(R"([{"id":"damage_reflection"}])");
        REQUIRE(parseCombatAbilities(json, abilities));
        CHECK(abilities.hasReflection());
        CHECK_EQ(abilities.reflection().flat, 0);
        for (const char* invalid : {R"({})", R"([{"id":"unknown"}])",
             R"([{"id":"damage_reflection"},{"id":"damage_reflection"}])",
             R"([{"id":"damage_reflection","ratio":11}])", R"([{"id":"damage_reflection","flat":-1}])",
             R"([{"id":"damage_reflection","ratio":true}])", R"([{"id":"damage_reflection","typo":1}])"})
        {
            json.Parse(invalid);
            CHECK_FALSE(parseCombatAbilities(json, abilities));
            CHECK(abilities.hasReflection());
        }
        json.Parse(R"([{"id":"damage_reflection","flat":1}])");
        CHECK_FALSE(parseCombatAbilities(json, abilities, true));
        json.Parse("[]");
        REQUIRE(parseCombatAbilities(json, abilities));
        CHECK_FALSE(abilities.hasReflection());
    }
}

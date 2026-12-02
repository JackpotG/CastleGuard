#include "Battle/SkillResources.h"

#include "doctest/doctest.h"

TEST_CASE("SkillResources owns mana spending, cooldown, regeneration and reset")
{
    SkillResources resources;
    resources.reset(2.0f);
    CHECK(resources.availability(0, 1.0f) == SkillResources::Availability::Ready);
    CHECK(resources.spend(0, 1.0f));
    CHECK(resources.mana() == doctest::Approx(70.0f));
    CHECK(resources.cooldownRemaining(0) == doctest::Approx(8.0f));
    CHECK(resources.availability(0, 1.0f) == SkillResources::Availability::CoolingDown);
    CHECK_FALSE(resources.spend(0, 1.0f));

    resources.advance(1.0f, 3.0f, false, false);
    CHECK(resources.mana() == doctest::Approx(81.0f));
    CHECK(resources.cooldownRemaining(0) == doctest::Approx(7.0f));
    CHECK_FALSE(resources.spend(2, 3.0f));
    CHECK(resources.availability(2, 3.0f) == SkillResources::Availability::NotEnoughMana);

    resources.advance(0.1f, 0.0f, true, true);
    CHECK(resources.mana() == doctest::Approx(100.0f));
    CHECK(resources.cooldownRemaining(0) == doctest::Approx(0.0f));
    resources.reset(0.0f);
    CHECK(resources.manaFraction() == doctest::Approx(1.0f));
    CHECK_FALSE(resources.spend(-1, 1.0f));
}

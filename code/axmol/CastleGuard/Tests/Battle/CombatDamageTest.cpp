#include "Battle/CombatDamage.h"
#include "doctest/doctest.h"

#include <limits>

TEST_SUITE("DamageReflection")
{
    TEST_CASE("flat, actual loss and incoming damage can be configured independently or combined")
    {
        // 攻击 10、护甲 4、实际扣 6：三种基数有意取不同值。
        CHECK_EQ(resolveCombatDamage(100, 10, 4, {3, 0, 0}).reflected, 3);
        CHECK_EQ(resolveCombatDamage(100, 10, 4, {0, .5f, 0}).reflected, 3);
        CHECK_EQ(resolveCombatDamage(100, 10, 4, {0, 0, .5f}).reflected, 5);
        CHECK_EQ(resolveCombatDamage(100, 10, 4, {2, .5f, 0}).reflected, 5);
        CHECK_EQ(resolveCombatDamage(100, 10, 4, {2, 0, .5f}).reflected, 7);
        const auto combined = resolveCombatDamage(100, 10, 4, {2, .5f, .5f});
        CHECK_EQ(combined.reflected, 10);
        CHECK_EQ(combined.remainingHealth, 94);
    }

    TEST_CASE("lethal hits use actual loss or raw damage as configured and still reflect")
    {
        const auto lethal = resolveCombatDamage(2.4f, 99, 0, {0, 1, 0});
        CHECK_EQ(lethal.remainingHealth, 0);
        CHECK_EQ(lethal.applied, doctest::Approx(2.4f));
        CHECK_EQ(lethal.reflected, 3);
        CHECK_EQ(resolveCombatDamage(2.4f, 99, 0, {0, 0, 1}).reflected, 99);
        CHECK_EQ(resolveCombatDamage(100, 5, 99, {0, 1, 0}).reflected, 1);
    }

    TEST_CASE("reflected damage ignores armor and cannot bounce between two reflectors")
    {
        const auto hit = resolveCombatDamage(100, 10, 4, {2, .5f, 0});
        const auto returned = resolveCombatDamage(20, hit.reflected, 999, {999, 10, 10}, DamageKind::Reflected);
        CHECK_EQ(returned.remainingHealth, 15);
        CHECK_EQ(returned.reflected, 0);
        CHECK_EQ(resolveCombatDamage(100, 10, 0, {}).reflected, 0);
        CHECK_EQ(resolveCombatDamage(100, 10, 0, {5, 1, 1}, DamageKind::Attack, true).reflected, 0);
        CHECK_EQ(resolveCombatDamage(0, 10, 0, {5, 1, 1}).reflected, 0);
        CHECK_EQ(resolveCombatDamage(100, 0, 0, {5, 1, 1}).reflected, 0);
    }

    TEST_CASE("magic damage bypasses armor and still respects blocking and reflection")
    {
        const auto magic = resolveCombatDamage(100, 40, 30, {0, .5f, 0}, DamageKind::Magic);
        CHECK_EQ(magic.remainingHealth, 60);
        CHECK_EQ(magic.reflected, 20);
        const auto blocked = resolveCombatDamage(100, 40, 30, {0, .5f, 0}, DamageKind::Magic, true);
        CHECK_EQ(blocked.remainingHealth, 100);
        CHECK_EQ(blocked.reflected, 0);
    }

    TEST_CASE("small positive reflection rounds up and invalid or huge inputs stay bounded")
    {
        CHECK_EQ(resolveCombatDamage(100, 1, 0, {0, .01f, 0}).reflected, 1);
        CHECK_EQ(resolveCombatDamage(100, 10, 0, {0, .1f, 0}).reflected, 1);
        CHECK_EQ(resolveCombatDamage(100, 100, 0, {0, 0, .15f}).reflected, 15);
        CHECK_EQ(resolveCombatDamage(100, 10, 0, {0, .15f, 0}).reflected, 2);
        CHECK_EQ(resolveCombatDamage(100, 10, 0, {-1, -1, -1}).reflected, 0);
        CHECK_EQ(resolveCombatDamage(100, 10, 0, {0, std::numeric_limits<float>::quiet_NaN(), 0}).reflected, 0);
        CHECK_EQ(resolveCombatDamage(99999, 99999, 0, {99999, 10, 10}).reflected, 99999);
    }

}

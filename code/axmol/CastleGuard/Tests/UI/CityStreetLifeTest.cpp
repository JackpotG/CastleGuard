#include "UI/CityStreetLife.h"
#include "doctest/doctest.h"

#include <cmath>

TEST_CASE("street patrol slows to salute, then resumes the same segment without catching up")
{
    for (int rate : {15, 30, 60})
    {
        CAPTURE(rate);
        StreetWalk guard({{425,540},{385,540},{385,390}}, 35, 1, .25f);
        const float tick = 1.f / rate;
        for (int frame = 1; frame <= rate * 2; ++frame)
        {
            const auto previous = guard.foot();
            guard.advance(tick, frame * tick);
            CHECK_LE(guard.foot().distance(previous), 35 * tick + .001f);
        }
        const auto here = guard.foot();
        CHECK(here.x > 385);
        CHECK(here.x < 415);
        CHECK_EQ(guard.stride(), 0);
        CHECK_EQ(guard.salute(), 1);
        for (int frame = 2 * rate + 1; frame <= 3 * rate; ++frame)
        {
            guard.advance(tick, frame * tick);
            CHECK(guard.foot().equals(here));
        }
        for (int frame = 3 * rate + 1; frame < 6 * rate; ++frame)
        {
            guard.advance(tick, frame * tick);
            if (guard.salute() > 0) CHECK(guard.foot().equals(here));
        }
        CHECK_EQ(guard.salute(), 0);
        CHECK_EQ(guard.foot().x, doctest::Approx(385));
        CHECK(guard.foot().y > -540);
        CHECK(guard.foot().y < -480);
    }
}

TEST_CASE("interrupted welcome retains the walker, its direction and unfinished pause")
{
    StreetWalk walker({{150,879},{255,879}}, 30, 1.4f, 5.5f);
    const float tick = 1.f / 60;
    CHECK_EQ(walker.facing(), -1);
    for (int i = 1; i <= 150; ++i) walker.advance(tick, i * tick);
    const auto stopped = walker.foot();
    CHECK_EQ(walker.facing(), 1);
    CHECK_EQ(walker.salute(), 1);
    for (int i = 0; i < 120; ++i) walker.advance(0, -1);
    CHECK(walker.foot().equals(stopped));
    CHECK_EQ(walker.salute(), 1);
    for (int i = 0; i < 20; ++i) walker.advance(tick, -1);
    CHECK(walker.foot().equals(stopped));
    CHECK(walker.salute() > 0);
    CHECK(walker.salute() < 1);
    for (int i = 0; i < 40; ++i) walker.advance(tick, -1);
    CHECK_EQ(walker.salute(), 0);
    CHECK_EQ(walker.facing(), -1);
    CHECK(walker.foot().x < stopped.x);
    CHECK(walker.foot().x > stopped.x - 16);

    StreetWalk waiting({{100,800},{200,800}}, 25, 3, 4.1f);
    for (int i = 1; i <= 6 * 60; ++i) waiting.advance(tick, tick * i);
    CHECK_EQ(waiting.foot().x, doctest::Approx(200));
    CHECK_EQ(waiting.stride(), 0);
    for (int i = 0; i < 2 * 60; ++i) waiting.advance(tick, -1);
    CHECK(waiting.foot().x < 200);
}

TEST_CASE("a route preserves distance across corners, stopovers, and repeated greetings")
{
    StreetWalk walker({{0,0},{30,40},{30,90}}, 25, 1, 0);
    walker.advance(1, -1);
    CHECK(walker.foot().fuzzyEquals({15,-20}, .001f));
    walker.advance(2, -1);
    CHECK(walker.foot().fuzzyEquals({30,-65}, .001f));
    walker.advance(7, -1);
    CHECK(walker.foot().fuzzyEquals({0,0}, .001f));
    for (int i = 0; i < 900; ++i)
    {
        const auto before = walker.foot();
        walker.advance(.08f, i % 58 * .08f);
        CHECK_LE(walker.foot().distance(before), 2.001f);
        CHECK_GE(walker.salute(), 0);
        CHECK_LE(walker.salute(), 1);
    }
}

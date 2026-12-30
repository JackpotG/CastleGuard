#include "UI/CityStreetLife.h"
#include "doctest/doctest.h"

#include <algorithm>
#include <cmath>

TEST_CASE("street patrol slows to salute, then resumes the same segment without catching up")
{
    for (int rate : {15, 30, 60})
    {
        CAPTURE(rate);
        StreetWalk guard({{425,540},{385,540},{385,390}}, 35, 1, {.05f, false, 93505}, CityPerson::Role::Sentinel);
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
    StreetWalk walker({{150,879},{255,879}}, 30, 1.4f, {.28f, true, 17}, CityPerson::Role::Sentinel);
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

    StreetWalk waiting({{100,800},{200,800}}, 25, 4.5f, {.98f, false, 91}, CityPerson::Role::Sentinel);
    for (int i = 1; i <= 6 * 60; ++i) waiting.advance(tick, tick * i);
    CHECK_EQ(waiting.foot().x, doctest::Approx(200));
    CHECK_EQ(waiting.stride(), 0);
    for (int i = 0; i < 7 * 60; ++i) waiting.advance(tick, -1);
    CHECK(waiting.foot().x < 200);
}

TEST_CASE("a route preserves distance across corners, stopovers, and repeated greetings")
{
    StreetWalk walker({{0,0},{30,40},{30,90}}, 25, 1, {0, false, 1}, CityPerson::Role::Reader);
    // 加减速改变每秒走过的距离，轨迹仍须沿折线，跨多个站点的大步与小步结果一致。
    auto continuous = walker;
    for (int i = 0; i < 600; ++i)
    {
        walker.advance(1.f / 60, -1);
        const auto p = walker.foot();
        if (p.y >= -40) CHECK(std::abs(4*p.x + 3*p.y) < .001f);
        else CHECK_EQ(p.x, doctest::Approx(30));
    }
    continuous.advance(10, -1);
    CHECK(continuous.foot().fuzzyEquals(walker.foot(), .002f));
    for (int i = 0; i < 900; ++i)
    {
        const auto before = walker.foot();
        walker.advance(.08f, i % 58 * .08f);
        CHECK_LE(walker.foot().distance(before), 2.001f);
        CHECK_GE(walker.salute(), 0);
        CHECK_LE(walker.salute(), 1);
    }
}

TEST_CASE("neighbors wander independently across multiple return trips at every frame rate")
{
    for (int rate : {15, 30, 60})
    {
        CAPTURE(rate);
        StreetWalk north({{62,889},{162,885},{272,887}}, 39, 1.8f, {.66f, false, 43323}, CityPerson::Role::Carrier);
        StreetWalk south({{275,1051},{232,1039},{168,1046},{150,1058}}, 23, 2.35f, {.39f, false, 86462},
                         CityPerson::Role::Neighbor);
        CHECK_NE(north.facing(), south.facing());
        std::vector<float> northTurns, southTurns;
        const float dt = 1.f / rate;
        auto sample = [&](StreetWalk& walk, std::vector<float>& turns, float t) {
            const auto foot = walk.foot();
            const auto facing = walk.facing();
            walk.advance(dt, -1);
            if (facing == walk.facing()) return;
            CHECK(foot.equals(walk.foot()));
            CHECK_EQ(walk.stride(), 0);
            CHECK(walk.turn() > 0);
            turns.push_back(t);
        };
        int oneMoving = 0;
        for (int i = 1; i <= rate * 60; ++i)
        {
            sample(north, northTurns, i * dt);
            sample(south, southTurns, i * dt);
            if ((north.stride() == 0) != (south.stride() == 0)) ++oneMoving;
        }
        REQUIRE_GE(northTurns.size(), 5u);
        REQUIRE_GE(southTurns.size(), 5u);
        CHECK(oneMoving > rate * 10);
        CHECK(southTurns.front() - northTurns.front() > 2.f);
        CHECK(std::abs((northTurns[1] - northTurns[0]) - (northTurns[2] - northTurns[1])) > .5f);
        int together = 0;
        for (float a : northTurns)
            for (float b : southTurns)
                if (std::abs(a - b) < .4f) ++together;
        CHECK_LE(together, 1);
    }
}

TEST_CASE("a new district opens mid-route with varied positions, headings and independent rhythms")
{
    std::minstd_rand city(20261230);
    int left = 0, right = 0;
    float lo = 272, hi = 62;
    for (int i = 0; i < 64; ++i)
    {
        const auto a = StreetWalk::Start::pick(city);
        const auto b = StreetWalk::Start::pick(city, &a);
        CHECK_NE(a.seed, b.seed);
        CHECK_GE(std::abs(a.progress - b.progress), .279f);
        StreetWalk carrier({{62,889},{162,885},{272,887}}, 39, 1.8f, a, CityPerson::Role::Carrier);
        StreetWalk neighbor({{275,1051},{232,1039},{168,1046},{150,1058}}, 23, 2.35f, b,
                            CityPerson::Role::Neighbor);
        CHECK_NE(carrier.facing(), neighbor.facing());
        const auto first = carrier.foot();
        CHECK(first.x > 62);
        CHECK(first.x < 272);
        CHECK(first.y >= -889);
        CHECK(first.y <= -885);
        lo = std::min(lo, first.x);
        hi = std::max(hi, first.x);
        const auto heading = carrier.facing();
        if (heading > 0) ++right;
        else ++left;
        carrier.advance(0, 0);
        CHECK(first.equals(carrier.foot()));
        carrier.advance(1.f / 30, -1);
        CHECK_GT((carrier.foot().x - first.x) * heading, 0);
        CHECK_LE(carrier.foot().distance(first), 39.f / 30 + .001f);
    }
    CHECK_GT(hi - lo, 120);
    CHECK_GT(left, 0);
    CHECK_GT(right, 0);
}

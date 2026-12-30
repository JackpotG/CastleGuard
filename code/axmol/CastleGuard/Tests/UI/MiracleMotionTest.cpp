#include "UI/MiracleMotion.h"
#include "doctest/doctest.h"

namespace
{
using Effect = oath::Miracles::Effect;
struct Invocation
{
    oath::Faith faith;
    oath::Miracles powers;
    oath::OathTuning tuning;
    MiracleMotion view;

    explicit Invocation(int branch)
    {
        faith.selected = branch;
        faith.tree[branch] = 15;
    }

    void cast(MonsterInstanceId id = 0)
    {
        const auto event = powers.invoke(faith, id, 10, 100, tuning);
        view.play(event, {360,156}, {100,490}, 1.1f, tuning, powers);
    }
    void tick(float dt)
    {
        powers.advance(dt);
        view.advance(dt, powers, {}, 0);
    }
};
}

TEST_CASE("miracle clock follows the remaining slow, a follow-up keeps the initial ray and ends once")
{
    for (int hz : {15, 30, 60})
    {
        CAPTURE(hz);
        Invocation run(0);
        run.tuning.slowSeconds = .6f;
        run.tuning.pierceMargin = 15;
        auto& view = run.view;
        run.cast();
        CHECK(view.effect == Effect::Slow);
        for (int i = 0; i < hz; ++i) run.tick(1.f / hz);
        CHECK(view.slowLeft == doctest::Approx(.2f).epsilon(.0001));
        const auto paused = view;
        run.tick(0);
        CHECK(view.slowLeft == paused.slowLeft);
        CHECK(view.age == paused.age);
        run.cast();
        CHECK(view.effect == Effect::Pierce);
        CHECK(view.width == 15);
        CHECK(view.heading == 1.1f);
        CHECK(view.origin.equals({360,156}));
        CHECK(run.powers.timeScale() == 1);
        for (int i = 0; i < 120; ++i) view.hit({float(i),460});
        CHECK(view.hitCount == view.impacts.size());
        run.tick(.12f);
        run.cast(); // 无效点击不应重播
        CHECK(view.age == .12f);
        run.tick(.5f);
        CHECK(view.effect == Effect::None);
    }
    Invocation completed(0);
    completed.cast();
    completed.tick(completed.view.slowDuration + .1f);
    CHECK(completed.view.effect == Effect::None);
}

TEST_CASE("miracle shield distinguishes heavy hit, barrier depletion and last stand")
{
    Invocation run(1);
    auto& view = run.view;
    run.cast();
    CHECK(view.heavy);
    CHECK(view.lastStand);
    const int base = run.powers.shieldRemaining();
    REQUIRE(base > 0);
    CHECK(run.powers.absorb(200, 10) == 0);
    view.block(150);
    run.tick(.05f);
    CHECK(view.shield == base);
    CHECK_FALSE(view.heavy);
    CHECK(view.blockX.value() == 150);
    CHECK(run.powers.absorb(base, 10) == 0);
    view.block(550);
    run.tick(.04f);
    CHECK(view.shield == 0);
    CHECK(view.blockX.value() == 550);
    CHECK(view.blockAge == .04f);
    run.tick(MiracleMotion::blockLife);
    CHECK(view.lastStand);
    CHECK(run.powers.absorb(20, 10) == 9);
    view.block({});
    run.tick(.05f);
    CHECK(view.effect == Effect::Shield);
    CHECK_FALSE(view.blockX.has_value());
    CHECK(view.shield == 0);
    CHECK(view.rescued);
    CHECK_FALSE(view.lastStand);
    run.tick(1);
    CHECK(view.effect == Effect::None);
}

TEST_CASE("miracle relayout clears stale contacts and keeps only continuing global effects")
{
    Invocation defense(1), clock(0), mark(2);
    defense.cast();
    defense.view.block(315);
    clock.cast();
    clock.tick(.5f);
    mark.cast(8);
    for (Invocation* run : {&defense, &clock, &mark})
        run->view.relayout({300, 129});
    CHECK(defense.view.effect == Effect::Shield);
    CHECK_FALSE(defense.view.blockX.has_value());
    CHECK(clock.view.effect == Effect::Slow);
    CHECK(clock.view.origin.equals({300, 129}));
    CHECK(clock.view.age == .5f);
    CHECK(mark.view.effect == Effect::None);
    CHECK(mark.view.target == 0);
}

TEST_CASE("miracle mark tracks the same monster, moves to its successor and yields to the configured volley")
{
    Invocation run(2);
    run.tuning.volleyRadius = 135;
    auto& view = run.view;
    run.cast();
    REQUIRE(view.effect == Effect::None);
    run.cast(21);
    view.advance(.23f, run.powers, {200,700}, 40);
    CHECK(view.center.equals({200,700}));
    run.powers.killed(21, 46);
    view.advance(.08f, run.powers, {356,536}, 21);
    CHECK(view.target == 46);
    CHECK(view.transferAge == 0);
    CHECK(view.previous.equals({200,700}));
    CHECK(view.center.equals({356,536}));
    CHECK(view.targetRadius == 21);
    run.cast(46);
    CHECK(view.effect == Effect::Volley);
    CHECK(view.target == 0);
    CHECK(view.width == 135);
    run.tick(MiracleMotion::strikeLife);
    CHECK(view.effect == Effect::None);
    Invocation lost(2);
    lost.cast(4);
    lost.view.advance(.05f, lost.powers, {}, 0);
    CHECK(lost.view.effect == Effect::None);
    Invocation expired(2);
    expired.cast(8);
    expired.powers.advance(200);
    expired.view.advance(.04f, expired.powers, {80,120}, 25);
    CHECK(expired.view.effect == Effect::None);
}

TEST_CASE("expedition training never appears as a combat miracle or spends a battle charge")
{
    Invocation run(oath::Faith::ReturnBranch);
    run.cast();
    CHECK(run.view.effect == Effect::None);
    CHECK_FALSE(run.powers.used());
    CHECK_FALSE(run.powers.followUp());
    run.faith.selected = 2;
    run.faith.tree[2] = 15;
    run.cast(11);
    CHECK(run.view.effect == Effect::Mark);
    CHECK(run.powers.followUp());
}

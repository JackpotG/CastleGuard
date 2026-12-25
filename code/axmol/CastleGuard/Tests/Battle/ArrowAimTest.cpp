#include "Battle/PlayerArcher.h"
#include "Battle/BowPose.h"
#include "doctest/doctest.h"
#include <cmath>

using ax::Vec2;
namespace
{
const Vec2 bow(360, 156.4f);
const Vec2 edge(690, 1168.8f);
const AimTarget walker{edge, Vec2(0, -75), 915, 15, false};

bool hits(const ArrowVolley& volley, AimTarget target)
{
    const auto& path = volley.arrows[0];
    Vec2 previous = target.center - path.origin;
    for (int frame = 1; frame <= 150; ++frame)
    {
        const float time = frame / 60.0f;
        const auto position = path.origin + path.direction * (volley.speed * time);
        auto travel = target.velocity * time;
        if (travel.length() > target.travel) travel = travel.getNormalized() * target.travel;
        const Vec2 relative = target.center + travel - position;
        if (ArrowAim::contactFraction(previous, relative, target.radius) <= 1.0f) return true;
        previous = relative;
    }
    return false;
}
}

TEST_SUITE("ArrowAim")
{
    TEST_CASE("independent switches preserve unassisted direction and timing")
    {
        PlayerArcher archer;
        const auto& tuning = archer.tuning();
        CHECK_EQ(tuning.campaignFireInterval, 1.0f);
        CHECK_EQ(tuning.fastFireInterval, doctest::Approx(.18));
        CHECK_EQ(tuning.arrowSpeed, 900.0f);
        ArrowAim aim;
        aim.add(walker);
        for (bool guide : {false, true})
        {
            auto plain = aim.plan(bow, 1.45f, edge, 1, tuning.arrowSpeed, false, guide);
            auto assisted = aim.plan(bow, 1.45f, edge, 1, tuning.arrowSpeed, true, guide);
            CHECK_EQ(plain.aim, edge);
            CHECK_FALSE(hits(plain, walker));
            CHECK(hits(assisted, walker));
            CHECK_EQ(assisted.arrows[0].damageable, guide);
            CHECK_LT(assisted.aim.y, edge.y);
        }
    }

    TEST_CASE("effective speed, stopping, close taps and bounded correction")
    {
        ArrowAim aim;
        aim.add(walker);
        const auto slow = aim.plan(bow, 1.45f, edge, 1, 750, true, true);
        const auto fast = aim.plan(bow, 1.45f, edge, 1, 1500, true, true);
        CHECK_LT(slow.aim.y, fast.aim.y);
        CHECK(hits(slow, walker));
        CHECK(hits(fast, walker));
        CHECK_EQ(aim.plan(bow, 1, bow, 1, 900, true, true).count, 0);
        CHECK_EQ(aim.plan(bow, 1, edge, 1, 0, true, true).aim, edge);
        const auto empty = edge - Vec2(50, 0);
        CHECK_EQ(aim.plan(bow, 1, empty, 1, 900, true, true).aim, empty);
        auto stopped = walker;
        stopped.travel = 8;
        aim.reset();
        aim.add(stopped);
        auto plan = aim.plan(bow, 1.45f, edge, 1, 900, true, true);
        CHECK(hits(plan, stopped));
        CHECK_LT(std::abs((plan.aim - bow).cross((edge - Vec2(0, 8) - bow).getNormalized())), .01f);
        aim.reset();
        aim.add({bow + Vec2(25, 100), Vec2::ZERO, 0, 15, false});
        const auto close = aim.plan(bow, 1, bow + Vec2(0, 100), 1, 900, true, true);
        CHECK_EQ(close.arrows[0].direction.x, doctest::Approx(sinf(AX_DEGREES_TO_RADIANS(3))));
    }

    TEST_CASE("a fast arrow cannot tunnel through a moving enemy between two frames")
    {
        CHECK_EQ(ArrowAim::contactFraction(Vec2(0, 40), Vec2(0, -60), 12), doctest::Approx(.22f));
        CHECK_GT(ArrowAim::contactFraction(Vec2(19, 40), Vec2(19, -60), 12), 1.0f);
        CHECK_GT(ArrowAim::contactFraction(Vec2(0, 40), Vec2(0, 39), 12), 1.0f);
        CHECK_EQ(ArrowAim::contactFraction(Vec2::ZERO, Vec2::ZERO, 12), 0);
    }

    TEST_CASE("even volleys align a real shaft instead of aiming the gap at a distant monster")
    {
        ArrowAim aim;
        const auto target = bow + Vec2(0, 900);
        aim.add({target, Vec2::ZERO, 0, 15, false});
        for (int count : {2, 4, 6, 8})
        {
            const auto plan = aim.plan(bow, 1.45f, target, count, 900, true, true);
            int contacts = 0;
            for (int i = 0; i < count; ++i) contacts += plan.arrows[i].damageable;
            CHECK_EQ(contacts, 1);
        }
    }

    TEST_CASE("the visible guide reaches the current silhouette independently of the flight prediction")
    {
        ArrowAim aim;
        const auto aimPoint = bow + Vec2(0, 930);
        aim.add({aimPoint, Vec2(0, -100), 900, 15, false});
        for (float speed : {450.f, 900.f, 1600.f})
        {
            const auto path = aim.plan(bow, 1, aimPoint, 1, speed, false, true).arrows[0];
            CHECK(path.damageable);
            CHECK(path.guideEnd == doctest::Approx(930 - BowPose::releaseReach - 15));
            CHECK(path.guideEnd > path.contact + 40);
        }
        aim.add({bow + Vec2(0, 180), Vec2::ZERO, 0, 19, true});
        const auto blocked = aim.plan(bow, 1, aimPoint, 1, 900, false, true).arrows[0];
        CHECK_FALSE(blocked.damageable);
        CHECK(blocked.guideEnd == doctest::Approx(180 - BowPose::releaseReach - 19));
        CHECK(aim.plan(bow, 1, aimPoint, 1, 900, false, false).arrows[0].guideEnd < 0);
        aim.reset();
        aim.add({bow + Vec2(100, 480), Vec2(-200, 0), 150, 18, false});
        const auto crossing = aim.plan(bow, 1, aimPoint, 1, 900, false, true).arrows[0];
        CHECK(crossing.damageable);
        CHECK(crossing.guideEnd < 0);
    }

    TEST_CASE("first obstruction determines guide, multishot matches mounted arrows")
    {
        ArrowAim aim;
        const auto target = bow + Vec2(0, 600);
        CHECK_LT(aim.plan(bow, 1, target, 1, 900, false, true).arrows[0].contact, 0);
        aim.add({bow + Vec2(0, 24), Vec2::ZERO, 0, 15, true});
        CHECK_EQ(aim.plan(bow, 1, target, 1, 900, false, true).arrows[0].contact, 0);
        aim.reset();
        aim.add({target, Vec2::ZERO, 0, 15, false});
        aim.add({bow + Vec2(0, 320), Vec2::ZERO, 0, 15, true});
        auto plan = aim.plan(bow, 1.45f, target, 1, 900, true, true);
        CHECK_FALSE(plan.arrows[0].damageable);
        CHECK_EQ(plan.arrows[0].contact, doctest::Approx(320 - 21 - BowPose::releaseReach * 1.45f));
        for (int count = 1; count <= ArrowVolley::CAPACITY; ++count)
        {
            const auto multi = aim.plan(bow, 1.45f, target, count, 900, false, true);
            REQUIRE_EQ(multi.count, count);
            for (int i = 0; i < count; ++i)
                CHECK_LT((multi.arrows[i].origin - bow - ArrowAim::loadedPosition(i, count) * 1.45f).length(), .001f);
        }
    }
}

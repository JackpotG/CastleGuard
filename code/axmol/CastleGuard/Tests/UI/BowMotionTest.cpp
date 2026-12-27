#include "Battle/ArrowAim.h"
#include "Scene/KingdomLayout.h"
#include "UI/BowMotion.h"
#include "doctest/doctest.h"

using namespace bow_motion;

TEST_SUITE("Sacred bow")
{
    TEST_CASE("the native rig reproduces the storyboard anchors through handoff and reload")
    {
        // 从交互分镜的满弦、交接中途、空弦、机架接防四个正面镜头取样。
        struct Reference
        {
            float time, control, age, head, nock, height, gap, tipX, tipY;
        };
        const Reference samples[] = {
            {1.62f, 1, 1, 52, 50.5072f, 11.32f, 15.55751f, 87.53113f, 10.47094f},
            {.2f, .52f, .315f, 55.28837f, 26.13224f, 5.53282f, 3.43177f, 78.68188f, 14.88279f},
            {2.59f, 1, .17f, 56, 19.91482f, 8.21501f, 12.84667f, 95.01874f, 9.11890f},
            {5.4f, 0, 1, 52, 53.152f, 0, 0, 69.29866f, 23.8f}
        };
        for (const auto& s : samples)
        {
            CAPTURE(s.time);
            CAPTURE(s.control);
            CAPTURE(s.age);
            const auto v = Pose::sample(s.time, s.control, BowPose::sample(.79f - s.age, .79f));
            CHECK(std::abs(v.bolt.head - s.head) < .001f);
            CHECK(std::abs(v.bolt.nock - s.nock) < .001f);
            CHECK(std::abs(v.height - s.height) < .001f);
            CHECK(std::abs(v.gap - s.gap) < .001f);
            CHECK(std::abs(v.tipX - s.tipX) < .001f);
            CHECK(std::abs(v.tipY - s.tipY) < .001f);
        }
    }

    TEST_CASE("both limbs reach the string through all draws and changes of control")
    {
        float worstHinge = 0, worstChord = 0, minLever = 1, minClearance = 100;
        for (int i = 0; i <= 60; ++i)
        {
            for (int j = 0; j <= 100; ++j)
            {
                const auto reload = BowPose::sample(1.f - j * .01f, 1.f);
                const auto v = Pose::sample(i * .19f + j * .02f, i / 60.f, reload);
                const float x = 37 + v.gap + v.lever * (39 * std::cos(v.tilt) - v.tip * std::sin(v.tilt));
                const float length = std::hypot(v.tipX * v.sx, (v.tail - v.tipY) * v.sy);
                worstHinge = std::max(worstHinge, std::abs(v.tipX - x));
                worstChord = std::max(worstChord, std::abs(v.halfChord - length));
                minLever = std::min(minLever, v.lever);
                if (v.load > 0)
                    minClearance = std::min(minClearance, kingdom_layout::pivotDepth - v.bolt.head);
            }
        }
        CHECK(worstHinge < .001f);
        CHECK(worstChord < .001f);
        CHECK(minLever > .45f);
        CHECK(minClearance >= 18.f);
    }

    TEST_CASE("the long tip stays inside the wall for every volley and rejoins its own physical ray")
    {
        for (int count = 1; count <= ArrowVolley::CAPACITY; ++count)
            for (int index = 0; index < count; ++index)
            {
                const float spread = ArrowAim::spread(index, count);
                const ax::Vec2 direction(-std::sin(spread), std::cos(spread));
                const auto origin = ArrowAim::loadedPosition(index, count);
                const auto relaxed = Pose::sample(.2f, 1, BowPose::sample(.76f, 1)).bolt;
                // 对任意瞄准角度，纵向分量不超过到弓心的距离。
                CHECK((origin + direction * relaxed.offset(0)).length() < kingdom_layout::pivotDepth);
                const auto bolt = Pose::sample(1, 1, {}).bolt;
                const auto exit = kingdom_layout::pivotDepth - BowPose::releaseReach;
                CHECK(bolt.offset(exit) == 0);
                CHECK(bolt.offset(exit + 300) == 0);
                float previous = -1;
                for (int d = 0; d <= 60; ++d)
                {
                    const float visible = d + bolt.offset(static_cast<float>(d));
                    REQUIRE(visible > previous);
                    previous = visible;
                }
            }
    }

    TEST_CASE("angled aim tucks the higher wing below the caption and keeps frontal feathers full size")
    {
        for (const float side : {-1.f, 1.f})
        {
            CHECK(featherFit(0, side * 18, -22, 0, side * 116, 81) == 1);
            for (int degree = -90; degree <= 90; ++degree)
            {
                const float turn = degree / degrees;
                const float ratio = featherFit(turn, side * 18, -22, 0, side * 116, 81);
                const float x = side * (18 + ratio * 116);
                const float extent = (22 + ratio * 81) * std::cos(turn) - x * std::sin(turn);
                CHECK(extent <= captionCenter - captionClearance + .001f);
                CHECK(ratio > .55f);
            }
        }
    }

    TEST_CASE("a volley moves immediately and the string leaves the same nock without advancing reload")
    {
        for (const float interval : {.18f, .79f, 1.f})
        {
            const auto bolt = Pose::sample(.3f, 1, {}).bolt;
            for (const float dt : {0.f, 1.f / 240, 1.f / 120, 1.f / 60})
            {
                const auto tail = bolt.tailAt(925 * dt);
                const auto reload = BowPose::sample(interval, interval, dt);
                const auto pose = Pose::sample(.3f + dt, 1, reload, tail);
                CHECK(reload.progress == doctest::Approx(dt / interval));
                if (pose.age <= .019f) CHECK(pose.bolt.nock == doctest::Approx(tail));
                CHECK(pose.bolt.nock + .001f >= tail);
                CHECK(std::isfinite(pose.lever));
            }
            CHECK(BowPose::sample(.8f * interval, interval, .35f * interval).arrow == 0.f);
            CHECK(BowPose::sample(.6f * interval, interval, .55f * interval).arrow ==
                  BowPose::sample(.6f * interval, interval).arrow);
        }
    }

    TEST_CASE("fletching catches the blade gust after release and across animation loops")
    {
        for (bool divine : {false, true})
        {
            const int lag = divine ? 3 : 2;
            const int frames = divine ? 30 : 8;
            CHECK(WindPose::sample(0, divine).headAlpha == 0.f);
            CHECK(WindPose::sample(.02f, divine).tailAlpha == 0.f);
            CHECK(WindPose::sample(.04f, divine).tailAlpha > 0.f);
            for (int tick = 0; tick < 3 * frames; ++tick)
            {
                const auto now = WindPose::sample((tick + .5f) / 50, divine);
                const auto later = WindPose::sample((tick + lag + .5f) / 50, divine);
                CHECK(now.headFrame == tick % frames);
                CHECK(later.tailFrame == now.headFrame);
                CHECK(now.tailAlpha < now.headAlpha);
            }
        }
    }

    TEST_CASE("one launch seal at the muzzle with no second or third pulse")
    {
        int changes = 0, previous = -1;
        for (int ms = 0; ms <= 1200; ++ms)
        {
            const int frame = sealFrame(ms / 1000.f);
            if (frame >= 0 && previous == -1) ++changes;
            if (frame >= 0) CHECK(frame >= previous);
            if (ms < 33 || ms >= 205) CHECK(frame == -1);
            previous = frame;
        }
        CHECK(changes == 1);
    }
}

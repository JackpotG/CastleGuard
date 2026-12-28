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
            {1.62f, 1, 1, 42.25f, 61.75f, 5.15f, 15, 85.08929f, 22.76505f},
            {.2f, .52f, .315f, 58.19647f, 45.80353f, 6.57451f, 5.00998f, 69.09900f, 12.73343f},
            {2.59f, 1, .17f, 61, 43, 12.88649f, 15, 86.26818f, 11.40868f},
            {5.4f, 0, 1, 48, 56, 0, 0, 65.22079f, 27.31735f}
        };
        for (const auto& s : samples)
        {
            CAPTURE(s.time);
            CAPTURE(s.control);
            CAPTURE(s.age);
            const auto v = Pose::sample(s.time, s.control, BowPose::sample(.79f - s.age, .79f));
            CHECK(std::abs(v.bolt.head() - s.head) < .001f);
            CHECK(std::abs(v.bolt.nock - s.nock) < .001f);
            CHECK(std::abs(v.height - s.height) < .001f);
            CHECK(std::abs(v.gap - s.gap) < .001f);
            CHECK(std::abs(v.tipX - s.tipX) < .001f);
            CHECK(std::abs(v.tipY - s.tipY) < .001f);
        }
    }

    TEST_CASE("only an explicit handoff changes the mount, even during a reversal")
    {
        Handoff bow;
        REQUIRE(bow.request(true));
        bow.advance(.44f);
        const float midway = bow.position();
        CHECK_FALSE(bow.request(true));
        CHECK(bow.elapsed() == doctest::Approx(.44));
        REQUIRE(bow.request(false, true));
        CHECK(bow.crisis());
        CHECK(bow.position() == midway);
        bow.advance(.2f);
        CHECK(bow.position() > midway);
        REQUIRE(bow.request(true));
        CHECK_FALSE(bow.crisis());
        for (float dt : {1.5f, 5.f, 30.f})
        {
            bow.advance(dt);
            CHECK(bow.position() == 0.f);
            CHECK(bow.automatic());
        }
    }

    TEST_CASE("a divine announcement waits for the briefing, fades once and leaves the field clear")
    {
        CaptionTime title;
        CHECK(title.advance(5.f, false, false) == 0.f);
        CHECK(title.advance(.016f, true, false) == 1.f);
        CHECK(title.advance(1.f, true, false) == 1.f);
        const auto fading = title.advance(.6f, true, false);
        CHECK(fading > 0.f);
        CHECK(fading < 1.f);
        CHECK(title.advance(.5f, true, false) == 0.f);
        CHECK(title.advance(.2f, false, false) == 0.f);
        CHECK(title.advance(.2f, true, false) == 0.f);
        title = {};
        CHECK(title.advance(120.f, true, true) == 1.f);
        CHECK(title.advance(1.f, false, true) == 0.f);
        CHECK(title.advance(.016f, true, true) == 1.f);
    }

    TEST_CASE("the loaded tip and the nock translate together during drawing, hovering and handoff")
    {
        for (float mode : {0.f, .5f, 1.f})
        {
            const auto loose = Pose::sample(1.62f, mode, BowPose::sample(.76f, 1)).bolt;
            const auto tight = Pose::sample(1.62f, mode, {}).bolt;
            CHECK(loose.head() - tight.head() > 12.f);
            CHECK(loose.head() - tight.head() == doctest::Approx(tight.nock - loose.nock));
            float last = loose.head();
            for (int i = 25; i <= 100; ++i)
            {
                const auto pose = Pose::sample(1.62f, mode, BowPose::sample(1.f - i * .01f, 1));
                CHECK(pose.bolt.head() <= last + .001f);
                CHECK(pose.tail * pose.sy - pose.height == doctest::Approx(pose.bolt.tailAt(0)));
                last = pose.bolt.head();
            }
        }
    }

    TEST_CASE("the divine bow draws from the grip, with the crystals and tips following the same stroke")
    {
        // 取相同悬浮相位，把弓心、蓝晶和弦钉都换算到弓座坐标，排除悬浮造成的假动作。
        const auto crystal = [](const Pose& v) { return v.hingeX * v.sx * std::sin(v.swing) - v.height; };
        const auto tip = [](const Pose& v) { return v.tipY * v.sy - v.height; };
        for (float time : {.62f, 1.12f, 1.62f, 2.12f})
        {
            const auto loose = Pose::sample(time, 1, BowPose::sample(.73f, 1));
            const auto mid = Pose::sample(time, 1, BowPose::sample(.45f, 1));
            const auto ready = Pose::sample(time, 1, {});
            const auto release = Pose::sample(time, 1, BowPose::sample(.93f, 1));
            CHECK(loose.height - mid.height > 4);
            CHECK(mid.height - ready.height > 2);
            CHECK(loose.height - ready.height > 11);
            CHECK(crystal(ready) - crystal(loose) > 12);
            CHECK(tip(ready) - tip(loose) > 15);
            CHECK(release.height > loose.height);
            CHECK(crystal(release) < crystal(loose));
            CHECK(ready.bolt.head() - ready.height == doctest::Approx(37.1f));
        }
    }

    TEST_CASE("the divine outer limb leaves the crystal along the inner limb and keeps its string pin")
    {
        const auto v = Pose::sample(1.62f, 1, {});
        // 去掉整臂共用的转角，只看接缝两边。金臂先沿内臂接出，中段才逐渐弯向弦钉。
        const float c = std::cos(v.tilt), s = std::sin(v.tilt);
        const auto slope = [&](float u, float end) {
            const float dx = 39 * (end - u), dy = v.gildedDepth(end) - v.gildedDepth(u);
            return degrees * std::atan2(v.sy * (dx * s + dy * c), v.sx * v.lever * (dx * c - dy * s));
        };
        CHECK(std::abs(std::atan2(v.sy * v.drift, v.sx * v.gap)) * degrees < 5);
        CHECK(std::abs(slope(0, .01f)) < 1);
        CHECK(std::abs(slope(.99f, 1)) < 1);
        CHECK(slope(.45f, .55f) > 10);
        CHECK(slope(.45f, .55f) < 22);
        CHECK(v.gildedDepth(0) == 0);
        CHECK(v.gildedDepth(1) == doctest::Approx(v.tip));
        CHECK(std::hypot(v.tipX * v.sx, v.tipY * v.sy) == doctest::Approx(91.72937f));
    }

    TEST_CASE("divine arms and all three feather roots stay rigid through release, draw and hover")
    {
        const auto ready = Pose::sample(1.62f, 1, {});
        const auto length = [](const Pose& v) { return std::hypot(v.tipX * v.sx, v.tipY * v.sy); };
        for (int i = 0; i <= 100; ++i)
        {
            const auto v = Pose::sample(i * .02f, 1, BowPose::sample(1 - i * .01f, 1));
            CAPTURE(i);
            CHECK(v.gap == ready.gap);
            CHECK(v.tilt == ready.tilt);
            CHECK(v.drift == ready.drift);
            CHECK(v.lever == ready.lever);
            CHECK(v.tip == ready.tip);
            CHECK(v.shoulder == 0);
            CHECK(length(v) == doctest::Approx(length(ready)));
            CHECK(v.halfChord == ready.halfChord);
            for (int rank = 0; rank < 3; ++rank)
            {
                const auto feather = v.pinion(rank, .5f);
                const auto resting = ready.pinion(rank, 0);
                const float c = std::cos(v.swing), s = std::sin(v.swing);
                // 逆转整臂后，羽根须回到相同的安装点。
                CHECK(feather.x * c + (feather.y + v.height) * s == doctest::Approx(17.3f));
                CHECK(-feather.x * s + (feather.y + v.height) * c == doctest::Approx(-10.f));
                CHECK(feather.angle - v.swing == doctest::Approx(resting.angle - ready.swing));
                CHECK(feather.sx == resting.sx);
                CHECK(feather.sy == resting.sy);
            }
        }
    }

    TEST_CASE("the mounted bow keeps the grip steady and flexes the outer limbs")
    {
        for (float mode : {0.f, .25f})
            for (float time : {.62f, 1.12f, 1.62f, 2.12f})
            {
                const auto ready = Pose::sample(time, mode, {});
                const auto loose = Pose::sample(time, mode, BowPose::sample(.77f, 1));
                CHECK(ready.sx == loose.sx);
                CHECK(ready.sy == loose.sy);
                const float hinge = (ready.hingeY - loose.hingeY) * ready.sy;
                const float travel = (ready.tipY - loose.tipY) * ready.sy;
                CHECK(hinge > 1.f);
                CHECK(travel > 10.f);
                CHECK(travel > 4 * hinge);
                CHECK(ready.tipX < loose.tipX);
                CHECK(ready.halfChord == loose.halfChord);
                for (int rank = 0; rank < 3; ++rank)
                {
                    const auto a = loose.pinion(rank, 0), b = ready.pinion(rank, 0);
                    CHECK(b.angle > a.angle + .09f);
                    CHECK(b.sx < a.sx);
                    CHECK(b.y > a.y);
                }
            }
    }

    TEST_CASE("mounted limbs spring past rest once, the feathers follow and rapid shots settle before reloading")
    {
        for (float interval : {.18f, .79f, 1.f})
        {
            const auto pose = [interval](float p) {
                return Pose::sample(1.62f, 0.f, BowPose::sample((1 - p) * interval, interval));
            };
            const auto start = pose(0), release = pose(.045f);
            CHECK(start.bend == doctest::Approx(1.f));
            CHECK(pose(.068f).bend < -.15f);
            CHECK(pose(.18f).bend > .05f);
            CHECK(std::abs(pose(.26f).bend) < .01f);
            CHECK(start.pinion(2, 0).angle - release.pinion(2, 0).angle >
                  start.pinion(0, 0).angle - release.pinion(0, 0).angle);
            CHECK(pose(.95f).bend == start.bend);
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
                const float armX = (v.hingeX + v.gap + v.lever * (39 * std::cos(v.tilt) - v.tip * std::sin(v.tilt))) * v.sx;
                const float armY = (v.hingeY + v.drift + 39 * std::sin(v.tilt) + v.tip * std::cos(v.tilt)) * v.sy;
                const float x = armX * std::cos(v.swing) - armY * std::sin(v.swing);
                const float y = armX * std::sin(v.swing) + armY * std::cos(v.swing);
                const float length = std::hypot(v.tipX * v.sx, (v.tail - v.tipY) * v.sy);
                worstHinge = std::max(worstHinge, std::hypot(v.tipX * v.sx - x, v.tipY * v.sy - y));
                worstChord = std::max(worstChord, std::abs(v.halfChord - length));
                minLever = std::min(minLever, v.lever);
                if (v.load > 0) CHECK(kingdom_layout::pivotDepth - v.bolt.head() >= 13.f);
                if (v.load == 1)
                    minClearance = std::min(minClearance, kingdom_layout::pivotDepth - v.bolt.head());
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
                for (int i = 0; i <= 100; ++i)
                {
                    const auto pose = Pose::sample(i * .017f, i * .01f, BowPose::sample(1 - i * .01f, 1));
                    if (!pose.load) continue;
                    const auto head = origin + direction * pose.bolt.offset(0);
                    // origin 是物理箭尖，tailAt 的零点在弓座，两者相差物理发射距离。
                    const auto nock = origin - direction * (BowPose::releaseReach + pose.bolt.tailAt(0));
                    CHECK(head.length() < kingdom_layout::pivotDepth - 2);
                    CHECK((head - nock).length() == doctest::Approx(104.f));
                }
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

    TEST_CASE("full divine wings keep their painted span across every step of the draw")
    {
        // 图集中每层羽根到羽尖的坐标，按原画换算。满弦、回弹和悬浮都不能改变翼展。
        constexpr float width[] = {116.f, 99.f, 96.5f};
        constexpr float height[] = {81.f, 57.f, 33.f};
        for (int rank = 0; rank < 3; ++rank)
        {
            const float expected = std::hypot(width[rank] * .937f, height[rank] * .904f);
            for (int i = 0; i <= 100; ++i)
            {
                const auto v = Pose::sample(i * .017f, 1, BowPose::sample(1 - i * .01f, 1));
                const auto feather = v.pinion(rank, 0);
                CHECK(std::hypot(width[rank] * feather.sx, height[rank] * feather.sy) == doctest::Approx(expected));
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

    TEST_CASE("critical growth cannot drag a departing arrow back into the string in a headwind")
    {
        for (float mode : {0.f, .5f, 1.f})
            for (float speed : {0.f, 270.f, 630.f, 900.f, 2000.f})
            {
                const auto bolt = Pose::sample(1.62f, mode, {}).bolt;
                float previous = bolt.nock;
                for (int i = 0; i <= 250; ++i)
                {
                    const float age = i * .001f, distance = speed * age;
                    const float scale = bolt.criticalScale(age, distance);
                    const float tail = bolt.tailAt(distance, scale);
                    REQUIRE(tail <= previous + .0001f);
                    previous = tail;
                    if (speed >= 900) CHECK(scale == doctest::Approx(1 + .22f * ease(.02f, .09f, age)));
                }
                CHECK(bolt.criticalScale(.25f, .25f * speed) == doctest::Approx(speed > 0 ? 1.22f : 1.f));
            }
    }

    TEST_CASE("fast arrows and slow volleys release the whole bow without snapping or folding it")
    {
        float worstChord = 0, worstSwing = 0, worstJump = 0;
        for (float interval : {.18f, .79f, 1.f, 2.f})
            for (float speed : {270.f, 900.f, 2000.f})
                for (bool critical : {false, true})
                {
                    const auto ready = Pose::sample(.62f, 1, {});
                    float previous = ready.tipY * ready.sy - ready.height;
                    for (int i = 0; i <= 400; ++i)
                    {
                        const float dt = interval * i / 2000.f;
                        const float scale = critical ? ready.bolt.criticalScale(dt, speed * dt) : 1.f;
                        const float tail = ready.bolt.tailAt(speed * dt, scale);
                        const auto reload = BowPose::sample(interval - dt, interval);
                        const auto v = Pose::sample(.62f + dt, 1, reload, tail);
                        const float tip = v.tipY * v.sy - v.height;
                        const float length = std::hypot(v.tipX * v.sx, (v.tail - v.tipY) * v.sy);
                        REQUIRE(std::isfinite(v.swing));
                        worstChord = std::max(worstChord, std::abs(length - v.halfChord));
                        worstSwing = std::max(worstSwing, std::abs(v.swing));
                        worstJump = std::max(worstJump, std::abs(tip - previous));
                        previous = tip;
                    }
                }
        CHECK(worstChord < .001f);
        CHECK(worstSwing * degrees < 8);
        CHECK(worstJump < 1.5f);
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

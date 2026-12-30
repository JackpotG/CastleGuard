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
            {1.62f, 1, 1, 42.25f, 61.75f, 5.15f, 15, 82.36836f, 37.33136f},
            {.2f, .52f, .315f, 58.19647f, 45.80353f, 6.57451f, 5.00998f, 72.29661f, 26.04850f},
            {2.59f, 1, .17f, 61, 43, 12.88649f, 15, 84.12405f, 28.84557f},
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

    TEST_CASE("return starts at the saved pose and matching orders leave the bow settled")
    {
        Handoff bow;
        for (const bool mounted : {true, false})
        {
            bow.prepare(mounted);
            CHECK_EQ(bow.automatic(), mounted);
            CHECK_EQ(bow.position(), mounted ? 0.f : 1.f);
            CHECK_EQ(bow.phase(), 1.f);
            CHECK_EQ(bow.request(false), mounted);
            bow.advance(2.f);
            CHECK_EQ(bow.position(), 1.f);
            CHECK_FALSE(bow.request(false));
            CHECK_EQ(bow.request(mounted), mounted);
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

    TEST_CASE("an empty string settles across both pins before the next arrow is nocked")
    {
        for (float control : {0.f, .25f, .5f, .75f, 1.f})
            for (float interval : {.18f, .79f, 1.f, 2.f})
            {
                const auto pose = [=](float progress) {
                    return Pose::sample(1.62f, control, BowPose::sample(interval * (1 - progress), interval));
                };
                const auto displacement = [](const Pose& v) { return (v.string.depth(0) - v.tipY) * v.sy; };
                CAPTURE(control);
                CAPTURE(interval);
                const auto first = pose(.104f), echo = pose(.141f);
                CHECK(displacement(first) == doctest::Approx(-2.6f));
                CHECK(displacement(echo) == doctest::Approx(.85f));
                CHECK(first.string.slope(0) == 0);
                CHECK(echo.string.slope(0) == 0);
                for (float t : {.16f, .19f, .22f, BowPose::nockStart})
                {
                    const auto v = pose(t);
                    CHECK(v.load == 0);
                    for (float u : {0.f, .25f, .5f, .75f, 1.f})
                        CHECK(v.string.depth(u) == doctest::Approx(v.tipY));
                }
            }
    }

    TEST_CASE("the reference recurve survives release, nocking, full draw and changes of control")
    {
        // 先消去整臂随拉弦的转角。中央金臂接近水平，蓝晶以外的弓梢有独立的下弯和反挑。
        for (float control : {0.f, .4f, .5f, .6f, .7f, 1.f})
        {
            float maxHingeDepth = 0, minDrop = 100;
            for (int frame = 0; frame <= 100; ++frame)
            {
                const auto v = Pose::sample(frame * .02f, control, BowPose::sample(1.f - frame * .01f, 1));
                maxHingeDepth = std::max(maxHingeDepth, std::abs(v.hingeY * v.sy));
                const float drop = (39 * std::sin(v.tilt) + v.tip * std::cos(v.tilt)) * v.sy;
                minDrop = std::min(minDrop, drop);
            }
            CAPTURE(control);
            CHECK(maxHingeDepth < 2.f);
            CHECK(minDrop > 16.f);
        }
        // 以红框中的满弦造型为准，记录机架上蓝晶和弦钉相对弓心的位置。
        const auto reference = Pose::sample(0, 0, {});
        CHECK(reference.hingeY * reference.sy == doctest::Approx(1.18f).epsilon(.01));
        CHECK(reference.tipX * reference.sx == doctest::Approx(62.19f).epsilon(.001));
        CHECK(reference.tipY * reference.sy == doctest::Approx(18.79f).epsilon(.001));
    }

    TEST_CASE("the released chord clears the grip and both crystals throughout handoff")
    {
        // 统一换算成弓座上的设计单位。中心宝石的下缘离弓心约 12，空弦还应留出一段透空。
        for (int step = 0; step <= 20; ++step)
        {
            const float control = step / 20.f;
            float grip = 100, joint = 100;
            for (float time : {.62f, 1.12f, 1.62f, 2.12f})
                for (float p : {.16f, .18f, .20f, .22f, BowPose::nockStart})
                {
                    const auto v = Pose::sample(time, control, BowPose::sample(1 - p, 1));
                    const float socket = v.hingeX * v.sx * std::sin(v.swing) + v.hingeY * v.sy * std::cos(v.swing);
                    grip = std::min(grip, v.string.depth(0) * v.sy);
                    joint = std::min(joint, v.tipY * v.sy - socket);
                }
            CAPTURE(control);
            CHECK(grip >= 17.f);
            CHECK(joint >= 12.f);
            if (control == 1) CHECK(grip >= 21.f);
        }
    }

    TEST_CASE("the clock tower displays a braced empty bow while the battle opens at full draw")
    {
        const auto empty = Pose::sample(0, 0, BowPose::unloaded());
        CHECK(empty.load == 0);
        CHECK(empty.draw == 0);
        CHECK(empty.string.depth(0) == empty.tipY);
        CHECK(empty.string.slope(0) == 0);
        CHECK(empty.tipY * empty.sy > 17.f);
        const auto ready = Pose::sample(0, 0, {});
        CHECK(ready.load == 1);
        CHECK(ready.draw == 1);
        CHECK(ready.string.depth(0) == doctest::Approx(ready.tail));
        CHECK(ready.tipY > empty.tipY);
    }

    TEST_CASE("the departing nock drives the string until it crosses the tips")
    {
        for (float control : {0.f, .5f, 1.f})
            for (float speed : {900.f, 2000.f})
            {
                const auto ready = Pose::sample(.52f, control, {});
                bool detached = false;
                for (int ms = 0; ms <= 82; ++ms)
                {
                    const float t = ms * .001f;
                    const float tail = ready.bolt.tailAt(speed * t);
                    const auto v = Pose::sample(.52f + t, control, BowPose::sample(1 - t, 1), tail);
                    const float pin = v.tipY * v.sy - v.height;
                    detached |= tail <= pin;
                    CHECK(v.string.depth(0) * v.sy - v.height == doctest::Approx(std::max(pin, tail)).epsilon(.0001));
                    if (detached) CHECK(v.string.slope(0) == 0);
                }
            }
    }

    TEST_CASE("an early hit drops the pulling force and the next arrow seats before taking tension")
    {
        for (float control : {0.f, .5f, 1.f})
        {
            const auto bolt = Pose::sample(1.62f, control, {}).bolt;
            const auto hit = Pose::sample(1.64f, control, BowPose::sample(.98f, 1), bolt.tailAt(40));
            CHECK(hit.string.depth(0) >= hit.tipY);
            for (int ms = 21; ms <= 400; ++ms)
            {
                const float t = ms * .001f;
                const auto v = Pose::sample(1.62f + t, control, BowPose::sample(1 - t, 1));
                if (v.load == 0) CHECK(v.string.slope(0) == 0);
                if (t < BowPose::nockStart)
                    CHECK(std::abs(v.string.depth(0) - v.tipY) * v.sy <= 2.601f);
                if (v.load > 0)
                    CHECK(v.string.depth(0) * v.sy - v.height == doctest::Approx(v.bolt.nock));
            }
        }
    }

    TEST_CASE("a slowing arrow cannot pull a loose string back into a corner")
    {
        for (float control : {0.f, .5f, 1.f})
            for (float interval : {.18f, .79f, 2.f})
            {
                const auto bolt = Pose::sample(.3f, control, {}).bolt;
                for (float progress : {.16f, .2f, .23f})
                {
                    const float age = progress * interval;
                    const auto v = Pose::sample(.3f + age, control, BowPose::sample(interval - age, interval),
                                               bolt.tailAt(270 * age, bolt.criticalScale(age, 270 * age)));
                    CHECK(v.string.depth(0) == doctest::Approx(v.tipY));
                    CHECK(v.string.slope(0) == doctest::Approx(0));
                }
            }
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
                if (pose.load > 0)
                    CHECK(pose.string.depth(0) * pose.sy - pose.height == doctest::Approx(pose.bolt.tailAt(0)));
                last = pose.bolt.head();
            }
        }
    }

    TEST_CASE("the divine bow draws from the grip, with the crystals and tips following the same stroke")
    {
        // 取相同悬浮相位，把弓心、蓝晶和弦钉都换算到弓座坐标，排除悬浮造成的假动作。
        const auto crystal = [](const Pose& v) {
            return v.hingeX * v.sx * std::sin(v.swing) + v.hingeY * v.sy * std::cos(v.swing) - v.height;
        };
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
        const float inner = degrees * std::atan2(v.hingeY * v.sy, v.hingeX * v.sx);
        const auto slope = [&](float u, float end) {
            const float dx = 39 * (end - u), dy = v.gildedDepth(end) - v.gildedDepth(u);
            return degrees * std::atan2(v.sy * (dx * s + dy * c), v.sx * v.lever * (dx * c - dy * s)) - inner;
        };
        CHECK(std::abs(std::atan2(v.sy * v.drift, v.sx * v.gap) * degrees - inner) < 1);
        CHECK(std::abs(slope(0, .01f)) < 1);
        CHECK(std::abs(slope(.99f, 1)) < 1);
        CHECK(slope(.45f, .55f) > 34);
        CHECK(slope(.45f, .55f) < 44);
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
            CHECK(v.shoulder == ready.shoulder);
            CHECK(length(v) == doctest::Approx(length(ready)));
            CHECK(v.halfChord == ready.halfChord);
            for (int rank = 0; rank < 3; ++rank)
            {
                const auto feather = v.pinion(rank, .5f);
                const auto resting = ready.pinion(rank, 0);
                const float c = std::cos(v.swing), s = std::sin(v.swing);
                // 逆转整臂后，羽根须回到相同的安装点。
                CHECK(feather.x * c + (feather.y + v.height) * s == doctest::Approx(17.3f));
                const float armDepth = 17.3f * v.hingeY * v.sy / (v.hingeX * v.sx);
                CHECK(-feather.x * s + (feather.y + v.height) * c == doctest::Approx(armDepth - 10.f));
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
                // 保持外臂的弯折，纵向与蓝晶一起运动，拉力主要表现为弓梢向内收。
                CHECK(travel == doctest::Approx(hinge));
                CHECK((loose.tipX - ready.tipX) * ready.sx > 4.f);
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

    TEST_CASE("the mounted recurve retains the same outline and the clamp follows the inner limb")
    {
        for (int i = 0; i <= 100; ++i)
        {
            const auto v = Pose::sample(0, 0, BowPose::sample(1.f - i * .01f, 1));
            // 反向转回画稿坐标，夹爪始终扣在内臂的同一个孔位。
            const float c = std::cos(v.shoulder), s = std::sin(v.shoulder);
            CHECK(v.clampX * c + v.clampY * s == doctest::Approx(25.f));
            CHECK(v.clampY * c - v.clampX * s == doctest::Approx(2.f));
            const float offset = (v.tipY - v.hingeY) * v.sy;
            CHECK(offset == doctest::Approx(17.614f).epsilon(.001));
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
                CHECK(v.string.depth(1) == v.tipY);
                if (v.load == 1) CHECK(v.string.wave == 0);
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

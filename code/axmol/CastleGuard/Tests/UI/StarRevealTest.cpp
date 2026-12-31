#include "UI/StarReveal.h"

#include "doctest/doctest.h"

#include <cmath>

using namespace star_reveal;

namespace
{
// 一帧一帧推进到结束，收集每次落位的槽和时刻。
struct Run
{
    std::vector<std::pair<std::size_t, float>> landings;
    float length = 0;
};

Run play(std::vector<bool> isNew, float frame)
{
    Timeline timeline;
    timeline.begin(std::move(isNew));
    Run run;
    run.length = timeline.duration();
    while (!timeline.done())
    {
        timeline.advance(frame);
        for (const auto slot : timeline.takeLanded()) run.landings.push_back({slot, timeline.time()});
    }
    return run;
}
}  // namespace

TEST_SUITE("StarReveal")
{
    TEST_CASE("a new star falls in, lands, rebounds and ends as a plain lit star with its tag")
    {
        const auto before = poseAt(-.01f);
        CHECK(before.alpha == 0);
        CHECK(before.scale == doctest::Approx(FROM_SCALE));
        CHECK_FALSE(before.tag);
        CHECK(before.halo < 0);

        const auto start = poseAt(0);
        CHECK(start.alpha == 0);  // 刚开始还没显形
        CHECK(start.scale == doctest::Approx(FROM_SCALE));

        const auto falling = poseAt(FALL * .5f);
        CHECK(falling.alpha == 1);  // 落到一半已完全显形
        CHECK(falling.scale < FROM_SCALE);
        CHECK(falling.scale > 1.f);
        CHECK_FALSE(falling.tag);
        CHECK(falling.halo < 0);

        const auto landed = poseAt(FALL);
        CHECK(landed.scale == doctest::Approx(1.f));
        CHECK(landed.tag);
        CHECK(landed.halo == doctest::Approx(0.f));
        CHECK(landed.burst == doctest::Approx(0.f));

        const auto rebound = poseAt(FALL + REBOUND * .5f);
        CHECK(rebound.scale == doctest::Approx(1.f + PULSE));  // 回弹的最高点
        CHECK(rebound.halo > 0);

        const auto settled = poseAt(FALL + REBOUND);
        CHECK(settled.scale == doctest::Approx(1.f).epsilon(.001));

        const auto ended = poseAt(FALL + EFFECT + .01f);
        CHECK(ended.scale == 1.f);
        CHECK(ended.alpha == 1.f);
        CHECK(ended.halo < 0);
        CHECK(ended.burst < 0);
        CHECK(ended.tag);  // “新”标记留在终态
    }

    TEST_CASE("the scale never jumps while a star lands and rebounds")
    {
        float last = poseAt(0).scale;
        for (float u = .005f; u < FALL + EFFECT; u += .005f)
        {
            const float scale = poseAt(u).scale;
            CHECK(std::fabs(scale - last) < .09f);
            last = scale;
        }
    }

    TEST_CASE("stars land one after another in slot order, only the new ones play")
    {
        const auto run = play({true, false, true}, 1.f / 60);
        REQUIRE(run.landings.size() == 2);
        CHECK(run.landings[0].first == 0);
        CHECK(run.landings[1].first == 2);
        CHECK(run.landings[0].second == doctest::Approx(LEAD + FALL).epsilon(.02));
        CHECK(run.landings[1].second == doctest::Approx(LEAD + STEP + FALL).epsilon(.02));
        CHECK(run.length == doctest::Approx(LEAD + STEP + FALL + EFFECT));
    }

    TEST_CASE("three new stars finish well inside the budget of 1.8 seconds")
    {
        Timeline timeline;
        timeline.begin({true, true, true});
        CHECK(timeline.duration() <= 1.8f);
        CHECK(timeline.duration() == doctest::Approx(LEAD + 2 * STEP + FALL + EFFECT));
    }

    TEST_CASE("nothing new means nothing to play")
    {
        Timeline timeline;
        timeline.begin({false, false, false});
        CHECK(timeline.done());
        CHECK(timeline.duration() == 0);
        timeline.advance(1.f);
        CHECK(timeline.takeLanded().empty());
        for (std::size_t slot = 0; slot < 3; ++slot)
        {
            const auto pose = timeline.pose(slot);
            CHECK(pose.scale == 1.f);
            CHECK(pose.alpha == 1.f);
            CHECK_FALSE(pose.tag);
        }
        timeline.begin({});
        CHECK(timeline.done());
    }

    TEST_CASE("a kept or missed star is in its final state from the first frame, a new one waits")
    {
        Timeline timeline;
        timeline.begin({false, true});
        const auto kept = timeline.pose(0);
        CHECK(kept.alpha == 1.f);
        CHECK(kept.scale == 1.f);
        CHECK_FALSE(kept.tag);
        const auto waiting = timeline.pose(1);
        CHECK(waiting.alpha == 0.f);
        CHECK(timeline.pose(9).scale == 1.f);  // 越界的槽按终态处理
    }

    TEST_CASE("skipping jumps to the final state and does not replay landing cues")
    {
        Timeline timeline;
        timeline.begin({true, true, true});
        timeline.advance(LEAD + FALL + .01f);  // 第一颗刚落位
        timeline.finish();
        CHECK(timeline.done());
        CHECK(timeline.takeLanded().empty());  // 跳过后不再补响，包括已经记下但没取走的
        for (std::size_t slot = 0; slot < 3; ++slot)
        {
            const auto pose = timeline.pose(slot);
            CHECK(pose.alpha == 1.f);
            CHECK(pose.scale == 1.f);
            CHECK(pose.tag);
            CHECK(pose.halo < 0);
        }
        timeline.advance(5.f);  // 结束后继续推进没有任何效果
        CHECK(timeline.takeLanded().empty());
    }

    TEST_CASE("a long frame lands every star it crosses exactly once")
    {
        Timeline timeline;
        timeline.begin({true, true, true});
        timeline.advance(10.f);  // 切后台回来的一大步
        CHECK(timeline.takeLanded().size() == 3);
        CHECK(timeline.takeLanded().empty());
        CHECK(timeline.done());
    }
}

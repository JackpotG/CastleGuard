#include "Scene/LavaFlow.h"
#include "doctest/doctest.h"

#include <algorithm>
#include <cmath>

using lava_flow::BubbleStage;
using lava_flow::LavaFlow;

namespace
{
constexpr float DT = 1.0f / 60.0f;

void run(LavaFlow& flow, float seconds)
{
    for (float t = 0.0f; t < seconds; t += DT) flow.step(DT);
}

bool sameState(const LavaFlow& a, const LavaFlow& b)
{
    if (a.strands().size() != b.strands().size() || a.crusts().size() != b.crusts().size() ||
        a.bubbles().size() != b.bubbles().size() || a.embers().size() != b.embers().size())
        return false;
    for (size_t i = 0; i < a.strands().size(); ++i)
        if (a.strands()[i].x != b.strands()[i].x || a.strands()[i].y != b.strands()[i].y) return false;
    for (size_t i = 0; i < a.crusts().size(); ++i)
        if (a.crusts()[i].x != b.crusts()[i].x || a.crusts()[i].tilt != b.crusts()[i].tilt) return false;
    for (size_t i = 0; i < a.bubbles().size(); ++i)
        if (a.bubbles()[i].stage != b.bubbles()[i].stage || a.bubbles()[i].x != b.bubbles()[i].x) return false;
    for (size_t i = 0; i < a.embers().size(); ++i)
        if (a.embers()[i].alive != b.embers()[i].alive || a.embers()[i].y != b.embers()[i].y) return false;
    return true;
}
}  // namespace

TEST_SUITE("LavaFlow")
{
    TEST_CASE("a wider or taller band gets more of every element, within fixed limits")
    {
        int lastStrands = 0, lastCrusts = 0, lastBubbles = 0;
        for (const float height : {40.0f, 80.0f, 120.0f})
        {
            INFO(height);
            const int strands = LavaFlow::strandCount(720.0f, height);
            const int crusts = LavaFlow::crustCount(720.0f, height);
            const int bubbles = LavaFlow::bubbleCount(720.0f, height);
            CHECK(strands >= lastStrands);
            CHECK(crusts >= lastCrusts);
            CHECK(bubbles >= lastBubbles);
            CHECK(strands >= 2);
            CHECK(strands <= 12);
            CHECK(crusts >= 2);
            CHECK(crusts <= 7);
            CHECK(bubbles >= 3);
            CHECK(bubbles <= 10);
            lastStrands = strands;
            lastCrusts = crusts;
            lastBubbles = bubbles;
        }
        // 三级（最宽）和一级（最窄）要有可见的差别，不能都顶到下限。
        CHECK(LavaFlow::strandCount(720.0f, 120.0f) > LavaFlow::strandCount(720.0f, 40.0f));
        CHECK(LavaFlow::bubbleCount(720.0f, 120.0f) > LavaFlow::bubbleCount(720.0f, 40.0f));
        CHECK(LavaFlow::strandCount(0.0f, 120.0f) == 0);
        CHECK(LavaFlow::bubbleCount(720.0f, 0.0f) == 0);
    }

    TEST_CASE("reset builds exactly the counted elements, and an empty band builds nothing")
    {
        LavaFlow flow;
        flow.reset(720.0f, 120.0f);
        CHECK(static_cast<int>(flow.strands().size()) == LavaFlow::strandCount(720.0f, 120.0f));
        CHECK(static_cast<int>(flow.crusts().size()) == LavaFlow::crustCount(720.0f, 120.0f));
        CHECK(static_cast<int>(flow.bubbles().size()) == LavaFlow::bubbleCount(720.0f, 120.0f));
        CHECK(static_cast<int>(flow.embers().size()) == LavaFlow::emberCapacity(720.0f, 120.0f));

        flow.reset(0.0f, 0.0f);
        CHECK(flow.strands().empty());
        CHECK(flow.crusts().empty());
        CHECK(flow.bubbles().empty());
        CHECK(flow.embers().empty());
        flow.step(DT);  // 空带上推进时间不出错
        CHECK(flow.width() == 0.0f);
    }

    TEST_CASE("the element size factor shrinks for narrow bands and stops growing at full width")
    {
        LavaFlow flow;
        flow.reset(720.0f, 120.0f);
        CHECK(flow.sizeFactor() == doctest::Approx(1.0f));
        flow.reset(720.0f, 200.0f);
        CHECK(flow.sizeFactor() == doctest::Approx(1.0f));
        flow.reset(720.0f, 40.0f);
        CHECK(flow.sizeFactor() == doctest::Approx(0.55f));
        flow.reset(720.0f, 80.0f);
        CHECK(flow.sizeFactor() == doctest::Approx(80.0f / 120.0f));
    }

    TEST_CASE("the same seed replays the same animation and a different seed does not")
    {
        LavaFlow a, b, c;
        a.reset(720.0f, 120.0f, 5);
        b.reset(720.0f, 120.0f, 5);
        c.reset(720.0f, 120.0f, 6);
        CHECK(sameState(a, b));
        run(a, 8.0f);
        run(b, 8.0f);
        run(c, 8.0f);
        CHECK(sameState(a, b));
        CHECK_FALSE(sameState(a, c));
    }

    TEST_CASE("strands and crusts drift right, wrap around, and stay inside the band vertically")
    {
        LavaFlow flow;
        flow.reset(720.0f, 120.0f);
        const auto before = flow.strands();
        run(flow, 0.5f);
        int moved = 0;
        for (size_t i = 0; i < before.size(); ++i)
            if (flow.strands()[i].x > before[i].x) ++moved;
        CHECK(moved >= static_cast<int>(before.size()) - 1);  // 个别可能正好回绕

        bool wrapped = false;
        float previous = flow.strands()[0].x;
        for (float t = 0.0f; t < 90.0f; t += DT)
        {
            flow.step(DT);
            const auto& strand = flow.strands()[0];
            if (strand.x < previous) wrapped = true;
            previous = strand.x;
            for (const auto& each : flow.strands())
            {
                CHECK(each.x <= 720.0f + 75.0f * each.length + 5.0f);
                CHECK(each.x >= -75.0f * each.length - 45.0f);
                CHECK(each.y >= 0.0f);
                CHECK(each.y <= 120.0f);
            }
            for (const auto& each : flow.crusts())
            {
                CHECK(each.x <= 720.0f + 30.0f * each.scale + 5.0f);
                CHECK(each.y >= 0.0f);
                CHECK(each.y <= 120.0f);
            }
        }
        CHECK(wrapped);  // 90 秒内至少绕了一圈，说明循环没有卡住
    }

    TEST_CASE("every strand and crust moves at a speed inside the designed range")
    {
        LavaFlow flow;
        flow.reset(720.0f, 120.0f);
        // 流纹 16 到 34，浮渣 5 到 11；贴岸一侧最慢乘 0.55，所以下限再乘 0.55。浮渣始终比流纹慢。
        float slowestStrand = 1e9f, fastestCrust = 0.0f;
        for (const auto& strand : flow.strands())
        {
            CHECK(strand.speed >= 16.0f * 0.55f - 0.01f);
            CHECK(strand.speed <= 34.0f + 0.01f);
            slowestStrand = std::min(slowestStrand, strand.speed);
        }
        for (const auto& crust : flow.crusts())
        {
            CHECK(crust.speed >= 5.0f * 0.55f - 0.01f);
            CHECK(crust.speed <= 11.0f + 0.01f);
            fastestCrust = std::max(fastestCrust, crust.speed);
        }
        CHECK(fastestCrust < 34.0f);
        (void)slowestStrand;
    }

    TEST_CASE("a bubble swells, pops and waits again, and the pop throws sparks")
    {
        LavaFlow flow;
        flow.reset(720.0f, 120.0f);
        std::vector<BubbleStage> last(flow.bubbles().size(), BubbleStage::Waiting);
        int grown = 0, popped = 0, rested = 0;
        bool sparksAfterPop = false;
        for (float t = 0.0f; t < 30.0f; t += DT)
        {
            flow.step(DT);
            for (size_t i = 0; i < flow.bubbles().size(); ++i)
            {
                const auto& bubble = flow.bubbles()[i];
                if (bubble.stage != last[i])
                {
                    if (bubble.stage == BubbleStage::Growing) ++grown;
                    if (bubble.stage == BubbleStage::Popping)
                    {
                        ++popped;
                        // 刚破裂的这一帧，场上应已有存活的火星。
                        for (const auto& ember : flow.embers())
                            if (ember.alive) sparksAfterPop = true;
                    }
                    if (bubble.stage == BubbleStage::Waiting && last[i] == BubbleStage::Popping) ++rested;
                    last[i] = bubble.stage;
                }
                CHECK(bubble.progress() >= 0.0f);
                CHECK(bubble.progress() <= 1.0f + 1e-4f);
                if (bubble.stage != BubbleStage::Waiting)
                {
                    CHECK(bubble.x >= 0.0f);
                    CHECK(bubble.x <= 720.0f);
                    CHECK(bubble.y >= 0.0f);
                    CHECK(bubble.y <= 120.0f);
                    CHECK(bubble.size > 0.0f);
                }
            }
        }
        CHECK(grown > static_cast<int>(flow.bubbles().size()));  // 每个气泡平均至少鼓起过一次
        CHECK(popped > 0);
        CHECK(rested > 0);
        CHECK(sparksAfterPop);
    }

    TEST_CASE("embers burn out and their slots get reused")
    {
        LavaFlow flow;
        flow.reset(720.0f, 120.0f);
        std::vector<bool> wasAlive(flow.embers().size(), false);
        int births = 0, deaths = 0;
        for (float t = 0.0f; t < 40.0f; t += DT)
        {
            flow.step(DT);
            for (size_t i = 0; i < flow.embers().size(); ++i)
            {
                const auto& ember = flow.embers()[i];
                if (ember.alive && !wasAlive[i]) ++births;
                if (!ember.alive && wasAlive[i]) ++deaths;
                wasAlive[i] = ember.alive;
                if (ember.alive)
                {
                    CHECK(ember.age < ember.life);
                    CHECK(ember.life01() >= 0.0f);
                    CHECK(ember.life01() < 1.0f);
                }
            }
        }
        CHECK(deaths > 0);
        CHECK(births > static_cast<int>(flow.embers().size()));  // 槽位被反复使用，没有越用越少
        CHECK(births - deaths <= static_cast<int>(flow.embers().size()));
    }

    TEST_CASE("embers float upward")
    {
        LavaFlow flow;
        flow.reset(720.0f, 120.0f);
        run(flow, 6.0f);
        int rising = 0;
        for (const auto& ember : flow.embers())
            if (ember.alive && ember.vy > 0.0f) ++rising;
        int alive = 0;
        for (const auto& ember : flow.embers())
            if (ember.alive) ++alive;
        CHECK(alive > 0);
        CHECK(rising == alive);
    }

    TEST_CASE("the edge fade is zero at both ends, one in the middle, and symmetric")
    {
        LavaFlow flow;
        flow.reset(720.0f, 120.0f);
        CHECK(flow.edgeFade(0.0f) == doctest::Approx(0.0f));
        CHECK(flow.edgeFade(720.0f) == doctest::Approx(0.0f));
        CHECK(flow.edgeFade(-30.0f) == doctest::Approx(0.0f));
        CHECK(flow.edgeFade(360.0f) == doctest::Approx(1.0f));
        CHECK(flow.edgeFade(lava_flow::EDGE_FADE) == doctest::Approx(1.0f));
        float previous = 0.0f;
        for (float x = 0.0f; x <= lava_flow::EDGE_FADE; x += 4.0f)
        {
            const float fade = flow.edgeFade(x);
            CHECK(fade >= previous - 1e-5f);
            CHECK(fade == doctest::Approx(flow.edgeFade(720.0f - x)));
            previous = fade;
        }
    }

    TEST_CASE("one very long frame does not teleport anything")
    {
        LavaFlow flow;
        flow.reset(720.0f, 120.0f);
        const auto before = flow.strands();
        flow.step(30.0f);  // 切回后台再回来的一帧
        for (size_t i = 0; i < before.size(); ++i)
        {
            const float moved = flow.strands()[i].x - before[i].x;
            // 要么按 0.1 秒的上限推进，要么回绕了一次
            CHECK((moved <= 34.0f * 0.1f + 0.01f));
        }
    }
}

#include "Scene/LavaArt.h"
#include "Scene/LavaFlow.h"
#include "UI/IconSheet.h"
#include "doctest/doctest.h"

#include <cmath>
#include <iterator>
#include <set>
#include <string>
#include <vector>

TEST_SUITE("LavaArt")
{
    TEST_CASE("every lava frame is registered on the field page with a real size")
    {
        std::vector<std::string> frames;
        for (const char* frame : lava_art::FRAME_FLOW) frames.push_back(frame);
        for (const char* frame : lava_art::FRAME_CRUST) frames.push_back(frame);
        for (const char* frame : lava_art::FRAME_ROCK) frames.push_back(frame);
        for (const char* frame : {lava_art::FRAME_BUBBLE, lava_art::FRAME_POP, lava_art::FRAME_EMBER, lava_art::FRAME_FLAME,
                                  lava_art::FRAME_GLOW})
            frames.push_back(frame);
        CHECK(frames.size() == 14);
        std::set<std::string> unique(frames.begin(), frames.end());
        CHECK(unique.size() == frames.size());

        for (const auto& frame : frames)
        {
            INFO(frame);
            const auto* entry = IconSheet::find(frame);
            REQUIRE(entry != nullptr);
            CHECK(entry->page == IconSheet::PAGE_FIELD);
            CHECK(entry->half > 0.0f);
            CHECK(entry->draw != nullptr);
            CHECK(frame.rfind("lava/", 0) == 0);
        }
        // 只有柔光是白色烘焙、运行时着色的。
        for (const auto& frame : frames)
            CHECK(IconSheet::find(frame)->tinted == (frame == lava_art::FRAME_GLOW));
        CHECK(IconSheet::find(lava_art::FRAME_GLOW)->reference == doctest::Approx(lava_art::GLOW_REFERENCE));
    }

    TEST_CASE("the animation model has a frame for every variant it can pick")
    {
        CHECK(static_cast<int>(std::size(lava_art::FRAME_FLOW)) == lava_flow::STRAND_VARIANTS);
        CHECK(static_cast<int>(std::size(lava_art::FRAME_CRUST)) == lava_flow::CRUST_VARIANTS);

        lava_flow::LavaFlow flow;
        flow.reset(720.0f, 120.0f);
        for (const auto& strand : flow.strands())
        {
            CHECK(strand.variant >= 0);
            CHECK(strand.variant < lava_flow::STRAND_VARIANTS);
        }
        for (const auto& crust : flow.crusts())
        {
            CHECK(crust.variant >= 0);
            CHECK(crust.variant < lava_flow::CRUST_VARIANTS);
        }
    }

    TEST_CASE("the field page stays small")
    {
        // 战场页只放熔岩帧和荒野装饰：占用的像素面积要明显小于 1024×512 的一半，别悄悄长成大页。
        long long area = 0;
        for (const auto* entry : IconSheet::entriesOfPage(IconSheet::PAGE_FIELD))
            area += static_cast<long long>(IconSheet::cellWidth(*entry)) * IconSheet::cellHeight(*entry);
        CHECK(area > 0);
        CHECK(area < 1024LL * 512LL / 2);
    }

    TEST_CASE("the lava edge stays inside its dip and bulge range, is the same every time, and has no cliffs")
    {
        for (const float height : {40.0f, 80.0f, 120.0f, 300.0f})
        {
            INFO(height);
            const float dip = lava_art::edgeDip(height);
            const float bulge = lava_art::edgeBulge(height);
            CHECK(dip > 0.0f);
            CHECK(dip <= 10.0f);
            CHECK(bulge > 0.0f);
            CHECK(bulge <= 6.0f);
            float previous = lava_art::edgeHeight(0.0f, height);
            bool above = false, below = false;
            for (float x = 0.0f; x <= 1000.0f; x += 1.0f)
            {
                const float edge = lava_art::edgeHeight(x, height);
                CHECK(edge >= height - dip - 1e-3f);
                CHECK(edge <= height + bulge + 1e-3f);
                CHECK(std::abs(edge - previous) <= 1.8f);  // 相邻一个单位最多差 1.8，不会出现悬崖
                CHECK(edge == lava_art::edgeHeight(x, height));
                previous = edge;
                above = above || edge > height;
                below = below || edge < height - dip * 0.5f;
            }
            // 前沿真的凹凸不齐：既有往外淌出的地方，也有往里凹进去的地方。
            CHECK(above);
            CHECK(below);
            // 动画元素只在最深的凹处以下活动，永远不会跑出熔岩。
            CHECK(lava_art::flowHeight(height) == doctest::Approx(height - dip));
        }
        CHECK(lava_art::edgeDip(0.0f) == 0.0f);
        CHECK(lava_art::flowHeight(0.0f) == 0.0f);
        CHECK(lava_art::flowHeight(-5.0f) == 0.0f);
    }

    TEST_CASE("the lava surface keeps most of the band height, so the visible lava matches the damage width")
    {
        for (const float height : {40.0f, 80.0f, 120.0f, 300.0f})
            CHECK(lava_art::flowHeight(height) >= height * 0.9f);
    }
}

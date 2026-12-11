#include "Scene/LavaArt.h"
#include "Scene/LavaFlow.h"
#include "UI/IconSheet.h"
#include "doctest/doctest.h"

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
}

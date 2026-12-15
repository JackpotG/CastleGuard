#include "Scene/BattlefieldArt.h"
#include "Scene/GroundTone.h"
#include "Scene/LavaArt.h"
#include "Scene/MoatBankArt.h"
#include "doctest/doctest.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace
{
moat_bank::Channel channelOf(float left, float bottom, float width, float height)
{
    moat_bank::Channel channel;
    channel.band = ax::Rect(left, bottom, width, height);
    return channel;
}
}  // namespace

TEST_SUITE("MoatBankArt")
{
    TEST_CASE("an empty band is no channel, and covers nothing")
    {
        moat_bank::Channel none;
        CHECK(none.empty());
        CHECK_FALSE(none.covers(ax::Vec2(100.0f, 0.0f), 50.0f));
        CHECK(channelOf(0.0f, 270.0f, 0.0f, 80.0f).empty());
        CHECK(channelOf(0.0f, 270.0f, 800.0f, 0.0f).empty());
        CHECK_FALSE(channelOf(-64.0f, 274.0f, 848.0f, 76.0f).empty());
    }

    TEST_CASE("the bank edge is exactly the lava edge: the same function, shifted to the band's position")
    {
        // 熔岩带在自己的局部坐标里用 edgeHeight 画前沿，河岸用战场坐标；两边必须是同一条线，拼接处才没有缝。
        const auto channel = channelOf(-64.0f, 274.0f, 848.0f, 76.0f);
        for (float x = -64.0f; x <= 784.0f; x += 13.0f)
        {
            INFO("x = " << x);
            CHECK(channel.edgeY(x) == doctest::Approx(274.0f + lava_art::edgeHeight(x + 64.0f, 76.0f)));
        }
    }

    TEST_CASE("a point is in the channel below the edge, plus a margin, and outside above it")
    {
        const auto channel = channelOf(0.0f, 270.0f, 720.0f, 80.0f);
        const float edge = channel.edgeY(360.0f);
        CHECK(channel.covers(ax::Vec2(360.0f, edge - 1.0f), 0.0f));
        CHECK_FALSE(channel.covers(ax::Vec2(360.0f, edge + 1.0f), 0.0f));
        CHECK(channel.covers(ax::Vec2(360.0f, edge + 8.0f), 12.0f));  // 余量：压着岸线的装饰也要让开
    }

    TEST_CASE("the bank is deterministic and never empty for any lava level")
    {
        for (float height : {40.0f, 76.0f, 116.0f, 296.0f})
            for (float width : {488.0f, 848.0f})
            {
                INFO("height = " << height << ", width = " << width);
                const auto first = moat_bank::pieces(width, height);
                const auto second = moat_bank::pieces(width, height);
                REQUIRE(first.size() == second.size());
                CHECK(first.size() > 60);
                for (size_t i = 0; i < first.size(); ++i)
                {
                    REQUIRE(first[i].points.size() == second[i].points.size());
                    CHECK(first[i].points[0].x == second[i].points[0].x);
                    CHECK(first[i].color.r == second[i].color.r);
                }
            }
        CHECK(moat_bank::pieces(0.0f, 80.0f).empty());
        CHECK(moat_bank::pieces(800.0f, 0.0f).empty());
    }

    TEST_CASE("every piece is a convex triangle or quad, because DrawNode fans a polygon from its first vertex")
    {
        for (float height : {40.0f, 76.0f, 116.0f, 296.0f})
            for (const auto& piece : moat_bank::pieces(848.0f, height))
            {
                INFO("height = " << height);
                const size_t n = piece.points.size();
                REQUIRE((n == 3 || n == 4));
                // 逆时针且每个拐角同向：相邻两条边的叉积都不为负。
                for (size_t i = 0; i < n; ++i)
                {
                    const auto& p0 = piece.points[i];
                    const auto& p1 = piece.points[(i + 1) % n];
                    const auto& p2 = piece.points[(i + 2) % n];
                    const float cross = (p1.x - p0.x) * (p2.y - p1.y) - (p1.y - p0.y) * (p2.x - p1.x);
                    CHECK(cross >= -1e-3f);
                }
            }
    }

    TEST_CASE("the pieces are flat fills: every colour is opaque enough to read and none is fully transparent")
    {
        for (const auto& piece : moat_bank::pieces(848.0f, 116.0f))
        {
            CHECK(piece.color.a > 0.3f);
            CHECK(piece.color.a <= 1.0f);
            CHECK(piece.color.r >= 0.0f);
            CHECK(piece.color.r <= 1.0f);
        }
    }

    TEST_CASE("the bank is painted back to front: earth, then cooled rock, then lava fissures")
    {
        using Kind = moat_bank::Piece::Kind;
        const auto pieces = moat_bank::pieces(848.0f, 116.0f);
        int last = 0;
        int belt = 0, lip = 0, fissure = 0;
        for (const auto& piece : pieces)
        {
            const int kind = static_cast<int>(piece.kind);
            CHECK(kind >= last);  // 顺序不能倒退
            last = kind;
            if (piece.kind == Kind::Belt) ++belt;
            else if (piece.kind == Kind::Lip) ++lip;
            else ++fissure;
        }
        CHECK(belt > 100);       // 四层焦土，每层铺满整条河岸
        CHECK(lip > 60);         // 每块岩两个面
        CHECK(fissure >= 8);
        CHECK(fissure < 80);
    }

    TEST_CASE("nothing is drawn under the lava edge, and nothing reaches far into the field")
    {
        const float width = 848.0f;
        for (float height : {40.0f, 76.0f, 116.0f})
            for (const auto& piece : moat_bank::pieces(width, height))
                for (const auto& point : piece.points)
                {
                    INFO("height = " << height);
                    const float edge = lava_art::edgeHeight(std::clamp(point.x, 0.0f, width), height);
                    // 冷却岩与裂口的根压进岸线 1 个单位，让它和熔岩咬合；裂口的底边有一定宽度而岸线有坡度，
                    // 一个底角还会再低几个单位。这些都在熔岩下面（熔岩盖在背景之上），看不见；焦土从岸线起。
                    // 往上最多这么远：一小段，不是往地里一路伸下去。
                    const float above = point.y - edge;
                    CHECK(above >= -4.0f);
                    CHECK(above <= 60.0f);
                }
    }

    TEST_CASE("the earth layers step darker toward the lava, and the outer edge is jagged, not a straight band")
    {
        using Kind = moat_bank::Piece::Kind;
        const float width = 848.0f, height = 116.0f;
        const auto pieces = moat_bank::pieces(width, height);
        float firstLuma = -1.0f, lastLuma = -1.0f;
        float lowestTop = 1e9f, highestTop = 0.0f;
        size_t firstBelt = pieces.size(), lastBelt = 0;
        for (size_t i = 0; i < pieces.size(); ++i)
            if (pieces[i].kind == Kind::Belt)
            {
                firstBelt = std::min(firstBelt, i);
                lastBelt = std::max(lastBelt, i);
            }
        const auto luma = [](const ax::Color4F& c) { return c.r * 0.30f + c.g * 0.59f + c.b * 0.11f; };
        firstLuma = luma(pieces[firstBelt].color);
        lastLuma = luma(pieces[lastBelt].color);
        CHECK(lastLuma < firstLuma);  // 最里一层比最外一层暗
        // 最外一层（最先画的那一批）的上沿高度不是一条直线。
        const int outerCount = static_cast<int>(std::ceil(width / 16.0f));
        for (int i = 0; i < outerCount; ++i)
        {
            const auto& piece = pieces[firstBelt + static_cast<size_t>(i)];
            const float top = piece.points[3].y - lava_art::edgeHeight(piece.points[3].x, height);
            lowestTop = std::min(lowestTop, top);
            highestTop = std::max(highestTop, top);
        }
        CHECK(highestTop - lowestTop > 15.0f);
    }

    TEST_CASE("the earth colours go through the same ground tone as the ground itself")
    {
        // 地面本体和河岸的泥土色用同一个色调函数：纯灰不变，有色相的向灰靠拢。
        const auto grey = ground_tone::apply(ax::Color4F(0.5f, 0.5f, 0.5f, 1.0f));
        CHECK(grey.g == doctest::Approx(0.5f));
        const auto toned = ground_tone::apply(ax::Color4F(0.45f, 0.44f, 0.28f, 1.0f));
        CHECK(std::abs(toned.r - toned.b) < std::abs(0.45f - 0.28f));
        CHECK(battlefield_art::GROUND_DESATURATION == ground_tone::DESATURATION);
    }

    TEST_CASE("without lava the placement table is unchanged")
    {
        const ax::Vec2 origin(0.0f, 0.0f);
        const ax::Size field(720.0f, 1280.0f);
        const auto plain = battlefield_art::props(origin, field, 270.0f);
        const auto beside = battlefield_art::propsBesideChannel(origin, field, 270.0f, moat_bank::Channel{});
        REQUIRE(plain.size() == beside.size());
        for (size_t i = 0; i < plain.size(); ++i)
        {
            CHECK(std::string(plain[i].frame) == std::string(beside[i].frame));
            CHECK(plain[i].position.x == beside[i].position.x);
            CHECK(plain[i].position.y == beside[i].position.y);
        }
    }

    TEST_CASE("with lava no prop stands in the channel, and a few scorch marks line the bank")
    {
        const ax::Vec2 origin(0.0f, 0.0f);
        const ax::Size field(720.0f, 1280.0f);
        const float wallTop = 270.0f;
        for (float height : {40.0f, 76.0f, 116.0f})
        {
            const auto channel = channelOf(-64.0f, wallTop + 4.0f, 848.0f, wallTop + height - (wallTop + 4.0f));
            const auto plain = battlefield_art::props(origin, field, wallTop);
            const auto beside = battlefield_art::propsBesideChannel(origin, field, wallTop, channel);
            INFO("height = " << height);
            int plainScorches = 0, besideScorches = 0;
            for (const auto& prop : plain)
                if (std::string(prop.frame) == battlefield_art::FRAME_SCORCH) ++plainScorches;
            for (const auto& prop : beside)
            {
                CHECK_FALSE(channel.covers(prop.position, 0.0f));
                if (std::string(prop.frame) == battlefield_art::FRAME_SCORCH) ++besideScorches;
            }
            CHECK(beside.size() >= plain.size() - 4 + 4);  // 最多去掉河道里的几件，再补四处岸边焦痕
            CHECK(besideScorches >= 4);
            CHECK(besideScorches <= plainScorches + 4);
        }
    }

    TEST_CASE("the shore scorch marks sit above the bank, off the road, inside the field")
    {
        const ax::Vec2 origin(0.0f, 0.0f);
        const ax::Size field(720.0f, 1280.0f);
        const float wallTop = 270.0f;
        const auto channel = channelOf(-64.0f, wallTop + 4.0f, 848.0f, 80.0f);
        const auto plain = battlefield_art::props(origin, field, wallTop);
        const auto beside = battlefield_art::propsBesideChannel(origin, field, wallTop, channel);
        // 新增的焦痕排在最前面。
        for (int i = 0; i < 4; ++i)
        {
            const auto& prop = beside[static_cast<size_t>(i)];
            INFO("scorch " << i);
            CHECK(std::string(prop.frame) == battlefield_art::FRAME_SCORCH);
            CHECK(prop.position.y > channel.edgeY(prop.position.x) + 20.0f);
            CHECK(std::abs(prop.position.x - 360.0f) > 720.0f * 0.14f);
            CHECK(prop.position.x >= 0.0f);
            CHECK(prop.position.x <= 720.0f);
        }
    }

    TEST_CASE("with lava the props are still field page first and game page last, so the batch breaks once")
    {
        const auto channel = channelOf(-64.0f, 274.0f, 848.0f, 76.0f);
        const auto props = battlefield_art::propsBesideChannel({0, 0}, {720.0f, 1280.0f}, 270.0f, channel);
        bool seenGamePage = false;
        for (const auto& prop : props)
        {
            INFO(prop.frame);
            const bool gamePage = IconSheet::find(prop.frame)->page == IconSheet::PAGE_GAME;
            if (gamePage) seenGamePage = true;
            else CHECK_FALSE(seenGamePage);
        }
    }
}

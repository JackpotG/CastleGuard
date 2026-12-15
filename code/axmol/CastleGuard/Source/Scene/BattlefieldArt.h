#pragma once

#include "Scene/GroundTone.h"
#include "Scene/MoatBankArt.h"
#include "UI/IconSheet.h"
#include "axmol.h"

#include <cmath>
#include <initializer_list>
#include <string>
#include <vector>

namespace battlefield_art
{
// 战场地面上的装饰：矢量原稿是唯一图形来源，开发版导出器把它们烘焙进图集，
// 运行时由 BattlefieldProps 按摆放表显示精灵；图集缺失时 IconView 退回这里的矢量绘制。
//
// 城墙外是“荒野”：干枯的草、裸土、碎石、枯树、白骨和焦痕，和城内修整过的绿地、石路区分开。
// 早先的绿色圆树冠、灰石和绿草丛三帧（ground/*）仍保留登记与原稿，但荒野不再摆放它们
// （石头除外，荒野里仍有零星小石）。新增的荒野装饰（field/*）在图集的战场页。
inline constexpr const char* FRAME_TREE = "ground/tree";
inline constexpr const char* FRAME_ROCK = "ground/rock";
inline constexpr const char* FRAME_TUFT = "ground/tuft";
inline constexpr const char* FRAME_DEAD_TREE = "field/dead-tree";
inline constexpr const char* FRAME_DRY_TREE = "field/dry-tree";
inline constexpr const char* FRAME_BOULDER = "field/boulder";
inline constexpr const char* FRAME_BONES = "field/bones";
inline constexpr const char* FRAME_SCORCH = "field/scorch";
inline constexpr const char* FRAME_DRY_TUFT = "field/dry-tuft";
inline constexpr const char* FRAME_WAR_BANNER = "field/war-banner";
// 烘焙时的参考尺寸（设计宽度 720 下的基准）。运行时按 size / reference 缩放。
// 树冠半径、石头半径、草丛高度；枯树与战旗是高度，巨石是主石半径，白骨与焦痕是整体的名义大小。
inline constexpr float DESIGN_WIDTH = 720.0f;
inline constexpr float TREE_REFERENCE = DESIGN_WIDTH * 0.043f;
inline constexpr float ROCK_REFERENCE = DESIGN_WIDTH * 0.015f;
inline constexpr float TUFT_REFERENCE = DESIGN_WIDTH * 0.014f;
inline constexpr float DEAD_TREE_REFERENCE = 60.0f;
inline constexpr float DRY_TREE_REFERENCE = 29.0f;
inline constexpr float BOULDER_REFERENCE = 22.0f;
inline constexpr float BONES_REFERENCE = 14.0f;
inline constexpr float SCORCH_REFERENCE = 26.0f;
inline constexpr float DRY_TUFT_REFERENCE = 10.0f;
inline constexpr float WAR_BANNER_REFERENCE = 80.0f;

// 以 center 为中心画一棵半径 radius 的树（含偏右下的投影）。
inline void drawTree(ax::DrawNode* art, const ax::Vec2& center, float radius)
{
    art->drawSolidCircle(center + ax::Vec2(radius * 0.20f, -radius * 0.30f),
                         radius * 1.1f, 0.0f, 18,
                         ax::Color4F(0.19f, 0.24f, 0.19f, 0.55f));
    art->drawSolidCircle(center, radius, 0.0f, 20,
                         ax::Color4F(0.20f, 0.32f, 0.22f, 1.0f));
    art->drawSolidCircle(center + ax::Vec2(-radius * 0.28f, radius * 0.19f),
                         radius * 0.65f, 0.0f, 16,
                         ax::Color4F(0.30f, 0.43f, 0.27f, 1.0f));
    art->drawSolidCircle(center + ax::Vec2(radius * 0.33f, radius * 0.26f),
                         radius * 0.57f, 0.0f, 16,
                         ax::Color4F(0.36f, 0.48f, 0.30f, 1.0f));
}

inline void drawRock(ax::DrawNode* art, const ax::Vec2& center, float r)
{
    const ax::Vec2 body[] = {center + ax::Vec2(-r, -r * 0.4f), center + ax::Vec2(r, -r * 0.4f),
                             center + ax::Vec2(r * 0.65f, r * 0.45f),
                             center + ax::Vec2(-r * 0.55f, r * 0.65f)};
    art->drawSolidPoly(body, 4, ax::Color4F(0.43f, 0.46f, 0.41f, 1.0f));
    art->drawLine(center + ax::Vec2(-r * 0.55f, r * 0.38f),
                  center + ax::Vec2(r * 0.53f, r * 0.20f),
                  ax::Color4F(0.65f, 0.67f, 0.58f, 0.8f), 1.5f);
}

// 草丛三根草叶从 base 向上散开，h 是草叶高度。
inline void drawTuft(ax::DrawNode* art, const ax::Vec2& base, float h)
{
    const ax::Color4F grass(0.19f, 0.34f, 0.22f, 0.9f);
    art->drawLine(base, base + ax::Vec2(-h * 0.6f, h), grass, 2.0f);
    art->drawLine(base, base + ax::Vec2(0.0f, h * 1.2f), grass, 2.0f);
    art->drawLine(base, base + ax::Vec2(h * 0.7f, h * 0.85f), grass, 2.0f);
}

// 一件地面装饰的摆放：帧名、落点（树和石头是中心，草丛是根部）、尺寸（树冠半径 / 石头半径 / 草叶高度）。
struct Prop
{
    const char* frame;
    ax::Vec2 position;
    float size;
};

// 地面装饰的摆放表，坐标按战场矩形归一化。
// 顺序就是绘制顺序：先是贴地的焦痕、白骨，再是草丛、巨石、树和战旗（都在图集的战场页，连着画只切一次贴图），
// 最后是零星小石（游戏页）。
inline std::vector<Prop> props(const ax::Vec2& origin, const ax::Size& visibleSize, float wallTop)
{
    const float width = visibleSize.width;
    const float depth = origin.y + visibleSize.height - wallTop;
    const auto p = [&](float x, float y) {
        return ax::Vec2(origin.x + width * x, wallTop + depth * y);
    };
    // 尺寸 = 设计宽度下的参考尺寸按屏宽缩放，再乘各件自己的倍率。
    // 每件的倍率是手工排的：越靠远端（y 越大）越小，和熔岩带里的“近大远小”方向一致。
    const auto sized = [&](float reference, float scale) { return width * (reference / DESIGN_WIDTH) * scale; };
    struct Detail { float x, y, scale; };
    const Detail scorches[] = {
        {0.50f, 0.035f, 1.3f}, {0.19f, 0.27f, 1.0f}, {0.80f, 0.17f, 0.9f}, {0.69f, 0.58f, 0.8f}, {0.30f, 0.84f, 0.7f},
    };
    const Detail bones[] = {
        {0.31f, 0.21f, 1.0f}, {0.70f, 0.43f, 0.9f}, {0.39f, 0.71f, 0.8f},
    };
    const Detail tufts[] = {
        {0.22f, 0.16f, 1.0f}, {0.81f, 0.25f, 1.0f}, {0.14f, 0.30f, 0.8f},
        {0.73f, 0.36f, 0.9f}, {0.27f, 0.48f, 0.9f}, {0.88f, 0.64f, 0.8f},
        {0.17f, 0.68f, 0.7f}, {0.70f, 0.83f, 0.6f}, {0.34f, 0.75f, 0.5f},
    };
    const Detail boulders[] = {
        {0.15f, 0.13f, 1.0f}, {0.85f, 0.41f, 1.05f}, {0.22f, 0.65f, 0.8f},
    };
    const Detail deadTrees[] = {
        {0.07f, 0.21f, 1.15f}, {0.92f, 0.29f, 1.0f}, {0.04f, 0.53f, 0.9f}, {0.94f, 0.66f, 0.85f},
    };
    const Detail dryTrees[] = {
        {0.11f, 0.40f, 0.85f}, {0.90f, 0.79f, 0.7f}, {0.12f, 0.82f, 0.65f},
    };
    const Detail banners[] = {
        {0.16f, 0.90f, 1.0f}, {0.84f, 0.90f, 1.0f},
    };
    const Detail rocks[] = {
        {0.16f, 0.12f, 1.2f}, {0.82f, 0.11f, 0.9f}, {0.10f, 0.35f, 0.8f},
        {0.86f, 0.42f, 1.1f}, {0.19f, 0.57f, 0.7f}, {0.78f, 0.71f, 0.6f},
        {0.30f, 0.90f, 0.4f}, {0.66f, 0.91f, 0.45f},
    };
    std::vector<Prop> result;
    for (const auto& d : scorches) result.push_back({FRAME_SCORCH, p(d.x, d.y), sized(SCORCH_REFERENCE, d.scale)});
    for (const auto& d : bones) result.push_back({FRAME_BONES, p(d.x, d.y), sized(BONES_REFERENCE, d.scale)});
    for (const auto& d : tufts) result.push_back({FRAME_DRY_TUFT, p(d.x, d.y), sized(DRY_TUFT_REFERENCE, d.scale)});
    for (const auto& d : boulders) result.push_back({FRAME_BOULDER, p(d.x, d.y), sized(BOULDER_REFERENCE, d.scale)});
    for (const auto& d : deadTrees) result.push_back({FRAME_DEAD_TREE, p(d.x, d.y), sized(DEAD_TREE_REFERENCE, d.scale)});
    for (const auto& d : dryTrees) result.push_back({FRAME_DRY_TREE, p(d.x, d.y), sized(DRY_TREE_REFERENCE, d.scale)});
    for (const auto& d : banners) result.push_back({FRAME_WAR_BANNER, p(d.x, d.y), sized(WAR_BANNER_REFERENCE, d.scale)});
    for (const auto& d : rocks) result.push_back({FRAME_ROCK, p(d.x, d.y), width * 0.015f * d.scale});
    return result;
}

// 有熔岩河时的装饰摆放：在 props() 的基础上，①去掉落进河道里（或压着岸线）的装饰，河道要留给熔岩；
// ②沿河岸补几处焦痕——还是荒野里那块焦痕的图（field/scorch），摆在裂缝外沿，让河岸的焦黑和地面上原有的焦痕连成一片。
// 没有河（channel 为空）时返回的就是 props()。焦痕是战场页的帧，排在最前面，仍然满足“战场页在前、游戏页在后”的顺序。
inline std::vector<Prop> propsBesideChannel(const ax::Vec2& origin, const ax::Size& visibleSize, float wallTop,
                                            const moat_bank::Channel& channel)
{
    auto all = props(origin, visibleSize, wallTop);
    if (channel.empty()) return all;

    const float width = visibleSize.width;
    std::vector<Prop> result;
    // 横向位置避开中间的道路（近墙处路宽约占 0.28）；离岸线的距离各不相同，不排成一条线。
    struct Shore { float x, away, scale; };
    const Shore shore[] = {{0.12f, 30.0f, 1.0f}, {0.29f, 38.0f, 1.15f}, {0.72f, 33.0f, 1.1f}, {0.89f, 40.0f, 0.9f}};
    for (const auto& s : shore)
    {
        const float x = origin.x + width * s.x;
        const float size = width * (SCORCH_REFERENCE / DESIGN_WIDTH) * s.scale;
        result.push_back({FRAME_SCORCH, ax::Vec2(x, channel.edgeY(x) + s.away), size});
    }
    for (const auto& prop : all)
        if (!channel.covers(prop.position, prop.size * 0.6f + 6.0f)) result.push_back(prop);
    return result;
}

// 荒野新增装饰的矢量原稿（原点：枯树、草丛、战旗在根部，其余在中心）。size 是各自的名义大小，见上面的参考尺寸。
void drawDeadTree(ax::DrawNode* art, const ax::Vec2& base, float height);
void drawDryTree(ax::DrawNode* art, const ax::Vec2& center, float radius);
void drawBoulder(ax::DrawNode* art, const ax::Vec2& center, float radius);
void drawBones(ax::DrawNode* art, const ax::Vec2& center, float size);
void drawScorch(ax::DrawNode* art, const ax::Vec2& center, float size);
void drawDryTuft(ax::DrawNode* art, const ax::Vec2& base, float height);
void drawWarBanner(ax::DrawNode* art, const ax::Vec2& base, float height);

// 画一件装饰的矢量版：烘焙原稿与图集缺失时的回退都走它。
inline void drawProp(ax::DrawNode* art, const Prop& prop)
{
    const std::string frame = prop.frame;
    if (frame == FRAME_TREE) drawTree(art, prop.position, prop.size);
    else if (frame == FRAME_ROCK) drawRock(art, prop.position, prop.size);
    else if (frame == FRAME_TUFT) drawTuft(art, prop.position, prop.size);
    else if (frame == FRAME_DEAD_TREE) drawDeadTree(art, prop.position, prop.size);
    else if (frame == FRAME_DRY_TREE) drawDryTree(art, prop.position, prop.size);
    else if (frame == FRAME_BOULDER) drawBoulder(art, prop.position, prop.size);
    else if (frame == FRAME_BONES) drawBones(art, prop.position, prop.size);
    else if (frame == FRAME_SCORCH) drawScorch(art, prop.position, prop.size);
    else if (frame == FRAME_DRY_TUFT) drawDryTuft(art, prop.position, prop.size);
    else drawWarBanner(art, prop.position, prop.size);
}

// 登记进图集的地面装饰帧。IconSheet 在构建登记表时调用。
std::vector<IconSheet::Entry> sheetEntries();

// 地面本体配色向暖灰靠拢的程度，0 为原色，1 为纯灰。
inline constexpr float GROUND_DESATURATION = ground_tone::DESATURATION;

// 城墙外的静态地形。所有坐标按战场矩形归一化，随可见尺寸一起重画。
// 地面本体：底色、枯草地与裸土、道路和车辙、路边栅栏。装饰另见 props()，远处的雾见 drawHaze()。
// 配色刻意和主城区分：城内是明亮的绿草地加灰米色石路，城外是干枯的橄榄褐荒野加暖褐泥路。
//
// battleLine 是城墙前那条踩实的深褐夯土“战线”（外缘高低不齐，里面撒碎石）。它是熔岩第一轮加的，原本给熔岩带垫底；
// 后来 Stark 指出：没有熔岩时地面不该有这块深色区域，有熔岩时它又会从窄熔岩上方露出来。所以两个背景现在都不画它，
// 基础版就是原来的战场地面。画法保留在这里（传 true 就能画出来，位置在道路之前），当前没有使用方。
inline void drawTerrain(ax::DrawNode* art, const ax::Vec2& origin,
                        const ax::Size& visibleSize, float wallTop, bool battleLine)
{
    const float width = visibleSize.width;
    const float depth = origin.y + visibleSize.height - wallTop;
    const auto p = [&](float x, float y) {
        return ax::Vec2(origin.x + width * x, wallTop + depth * y);
    };
    // 地面配色向暖灰靠拢：城墙是灰蓝的石头，熔岩是整个画面里唯一高饱和的亮色，荒野不再用偏黄绿的橄榄色去抢。
    const auto tone = [](ax::Color4F color) { return ground_tone::apply(color); };
    const auto poly = [&](std::initializer_list<ax::Vec2> points, const ax::Color4F& color) {
        art->drawSolidPoly(points.begin(), static_cast<int>(points.size()), tone(color));
    };

    art->drawSolidRect(p(0.0f, 0.0f), p(1.0f, 1.0f), tone(ax::Color4F(0.37f, 0.36f, 0.25f, 1.0f)));

    // 不规则的枯黄草地、深色苔原和裸土让道路融入场景，同时留出两侧的刷怪空间。
    poly({p(0.00f, 0.03f), p(0.23f, 0.06f), p(0.29f, 0.27f),
          p(0.18f, 0.48f), p(0.00f, 0.40f)},
         ax::Color4F(0.45f, 0.44f, 0.28f, 1.0f));
    poly({p(0.75f, 0.15f), p(1.00f, 0.07f), p(1.00f, 0.49f),
          p(0.81f, 0.45f), p(0.72f, 0.31f)},
         ax::Color4F(0.43f, 0.42f, 0.27f, 1.0f));
    poly({p(0.00f, 0.68f), p(0.18f, 0.59f), p(0.33f, 0.80f),
          p(0.27f, 1.00f), p(0.00f, 1.00f)},
         ax::Color4F(0.29f, 0.30f, 0.21f, 1.0f));
    poly({p(0.77f, 0.61f), p(1.00f, 0.58f), p(1.00f, 1.00f),
          p(0.74f, 1.00f), p(0.69f, 0.79f)},
         ax::Color4F(0.31f, 0.32f, 0.22f, 1.0f));
    poly({p(0.04f, 0.45f), p(0.16f, 0.50f), p(0.20f, 0.62f),
          p(0.08f, 0.66f), p(0.00f, 0.56f)},
         ax::Color4F(0.46f, 0.38f, 0.27f, 0.9f));
    poly({p(0.80f, 0.40f), p(0.93f, 0.36f), p(0.99f, 0.52f), p(0.88f, 0.56f)},
         ax::Color4F(0.45f, 0.37f, 0.26f, 0.9f));
    poly({p(0.22f, 0.70f), p(0.33f, 0.74f), p(0.30f, 0.86f), p(0.20f, 0.82f)},
         ax::Color4F(0.40f, 0.38f, 0.33f, 0.8f));

    if (battleLine)
    {
        // 城墙前被反复踩踏的空地：深褐色的夯土，外缘高低不齐，里面撒一些碎石。
        // 熔岩带原本铺在这块地上，没有熔岩时它让城墙脚下有一圈“战线”的感觉（现在两个背景都不画它，见上）。
        poly({p(0.00f, 0.00f), p(1.00f, 0.00f), p(1.00f, 0.095f), p(0.90f, 0.118f), p(0.78f, 0.096f),
              p(0.64f, 0.122f), p(0.50f, 0.100f), p(0.36f, 0.125f), p(0.22f, 0.098f), p(0.10f, 0.120f),
              p(0.00f, 0.100f)},
             ax::Color4F(0.32f, 0.27f, 0.21f, 1.0f));
        poly({p(0.00f, 0.00f), p(1.00f, 0.00f), p(1.00f, 0.050f), p(0.90f, 0.062f), p(0.70f, 0.048f),
              p(0.50f, 0.064f), p(0.30f, 0.050f), p(0.10f, 0.062f), p(0.00f, 0.050f)},
             ax::Color4F(0.26f, 0.22f, 0.17f, 0.7f));
        for (int i = 0; i < 14; ++i)
        {
            const float x = 0.04f + 0.068f * static_cast<float>(i);
            const float y = 0.010f + 0.075f * std::fmod(static_cast<float>(i) * 0.37f, 1.0f);
            const float r = width * 0.006f;
            const ax::Vec2 pebble[] = {p(x, y) + ax::Vec2(-r, -r * 0.6f), p(x, y) + ax::Vec2(r, -r * 0.6f),
                                       p(x, y) + ax::Vec2(r * 0.4f, r * 0.7f), p(x, y) + ax::Vec2(-r * 0.7f, r * 0.5f)};
            art->drawSolidPoly(pebble, 4, ax::Color4F(0.43f, 0.38f, 0.31f, 1.0f));
        }
    }

    // 路向远处收窄，宽度与城门相接；两条车辙延续同一透视方向。泥路比城内的石路更暖、更深。
    poly({p(0.36f, 0.00f), p(0.64f, 0.00f), p(0.565f, 1.00f), p(0.435f, 1.00f)},
         ax::Color4F(0.43f, 0.35f, 0.25f, 1.0f));
    poly({p(0.39f, 0.00f), p(0.61f, 0.00f), p(0.55f, 1.00f), p(0.45f, 1.00f)},
         ax::Color4F(0.60f, 0.50f, 0.36f, 1.0f));
    poly({p(0.425f, 0.00f), p(0.435f, 0.00f), p(0.475f, 1.00f), p(0.471f, 1.00f)},
         ax::Color4F(0.46f, 0.37f, 0.26f, 0.8f));
    poly({p(0.565f, 0.00f), p(0.575f, 0.00f), p(0.529f, 1.00f), p(0.525f, 1.00f)},
         ax::Color4F(0.46f, 0.37f, 0.26f, 0.8f));
    poly({p(0.44f, 0.14f), p(0.55f, 0.19f), p(0.53f, 0.35f), p(0.47f, 0.31f)},
         ax::Color4F(0.66f, 0.57f, 0.42f, 0.5f));
    poly({p(0.48f, 0.58f), p(0.54f, 0.62f), p(0.52f, 0.76f), p(0.46f, 0.72f)},
         ax::Color4F(0.66f, 0.57f, 0.42f, 0.4f));

    // 靠边的旧栅栏只用于环境叙事，仍位于怪物节点下方。
    const ax::Color4F wood(0.34f, 0.28f, 0.20f, 1.0f);
    for (float side : {0.025f, 0.975f})
    {
        const float direction = side < 0.5f ? 1.0f : -1.0f;
        for (int i = 0; i < 3; ++i)
        {
            const ax::Vec2 stake = p(side + direction * 0.035f * i,
                                     0.66f + 0.035f * i);
            art->drawLine(stake + ax::Vec2(0.0f, -8.0f),
                          stake + ax::Vec2(0.0f, 12.0f), wood, 4.0f);
            if (i < 2)
                art->drawLine(stake + ax::Vec2(0.0f, 4.0f),
                              p(side + direction * 0.035f * (i + 1),
                                0.66f + 0.035f * (i + 1)) + ax::Vec2(0.0f, 4.0f),
                              wood, 3.0f);
        }
    }
}

// 基础版背景：没有熔岩河时用。就是荒野的地形：底色、草地与裸土、道路和车辙、栅栏，没有深色的战线。
inline void drawGround(ax::DrawNode* art, const ax::Vec2& origin,
                       const ax::Size& visibleSize, float wallTop)
{
    drawTerrain(art, origin, visibleSize, wallTop, false);
}

// 熔岩河衔接版背景：有熔岩河时用。基础版的地形，加上河岸（焦土、冷却岩、裂口、河床）；
// 河岸是这张背景的一部分，和地形画在同一个 DrawNode 里，用同样平涂多边形的画法和同一套地面色调。
// 两个背景的差别就只有河岸：没有熔岩的地方，画面和基础版一模一样。
// 熔岩本身盖在河道上，岸线是 lava_art::edgeHeight，两边共用，所以拼接处没有缝。channel 为空时等同基础版。
inline void drawGroundWithMoat(ax::DrawNode* art, const ax::Vec2& origin, const ax::Size& visibleSize, float wallTop,
                               const moat_bank::Channel& channel)
{
    if (channel.empty())
    {
        drawGround(art, origin, visibleSize, wallTop);
        return;
    }
    drawGround(art, origin, visibleSize, wallTop);
    moat_bank::draw(art, channel.band);
}

// 远处的雾：从战场中段起向远端渐浓的偏冷浅灰蓝（大气透视：越远越淡、越偏蓝），
// 站在城墙上向外望，天边是一层薄雾，出怪的一端因此显得遥远，也和明亮的城内区分。
// 和地面画在同一个 DrawNode 里（在装饰之下）：远端的树和战旗不被雾盖住，反而更容易看清，也省一次绘制。
inline void drawHaze(ax::DrawNode* art, const ax::Vec2& origin,
                     const ax::Size& visibleSize, float wallTop)
{
    const float width = visibleSize.width;
    const float depth = origin.y + visibleSize.height - wallTop;
    const auto p = [&](float x, float y) {
        return ax::Vec2(origin.x + width * x, wallTop + depth * y);
    };
    const ax::Color4F clear(0.50f, 0.55f, 0.63f, 0.0f);
    const ax::Color4F dense(0.50f, 0.55f, 0.63f, 0.62f);
    const ax::Vec2 lower[3] = {p(0.0f, 0.35f), p(1.0f, 0.35f), p(1.0f, 1.0f)};
    const ax::Color4F lowerColors[3] = {clear, clear, dense};
    const ax::Vec2 upper[3] = {p(0.0f, 0.35f), p(1.0f, 1.0f), p(0.0f, 1.0f)};
    const ax::Color4F upperColors[3] = {clear, dense, dense};
    art->drawColoredTriangle(lower, lowerColors);
    art->drawColoredTriangle(upper, upperColors);
}

// 完整的矢量版战场外景（地面 + 全部装饰），保留作参考与回退；运行时地面用 drawGround，装饰用精灵。
inline void drawExterior(ax::DrawNode* art, const ax::Vec2& origin,
                         const ax::Size& visibleSize, float wallTop)
{
    drawGround(art, origin, visibleSize, wallTop);
    for (const auto& prop : props(origin, visibleSize, wallTop))
        drawProp(art, prop);
}
}  // namespace battlefield_art

#pragma once

#include "UI/IconSheet.h"
#include "axmol.h"

#include <initializer_list>
#include <string>
#include <vector>

namespace battlefield_art
{
// 战场地面上的树、石头、草丛：矢量原稿是唯一图形来源，开发版导出器把它们烘焙进图集，
// 运行时由 BattlefieldProps 按摆放表显示精灵；图集缺失时 IconView 退回这里的矢量绘制。
inline constexpr const char* FRAME_TREE = "ground/tree";
inline constexpr const char* FRAME_ROCK = "ground/rock";
inline constexpr const char* FRAME_TUFT = "ground/tuft";
// 烘焙时的参考尺寸（设计宽度 720 下的基准）：树冠半径、石头半径、草丛高度。运行时按 size / reference 缩放。
inline constexpr float DESIGN_WIDTH = 720.0f;
inline constexpr float TREE_REFERENCE = DESIGN_WIDTH * 0.043f;
inline constexpr float ROCK_REFERENCE = DESIGN_WIDTH * 0.015f;
inline constexpr float TUFT_REFERENCE = DESIGN_WIDTH * 0.014f;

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
inline std::vector<Prop> props(const ax::Vec2& origin, const ax::Size& visibleSize, float wallTop)
{
    const float width = visibleSize.width;
    const float depth = origin.y + visibleSize.height - wallTop;
    const auto p = [&](float x, float y) {
        return ax::Vec2(origin.x + width * x, wallTop + depth * y);
    };
    struct Detail { float x, y, scale; };
    const Detail trees[] = {
        {0.07f, 0.17f, 1.15f}, {0.91f, 0.23f, 1.05f},
        {0.04f, 0.47f, 0.93f}, {0.94f, 0.55f, 0.88f},
        {0.11f, 0.78f, 0.70f}, {0.91f, 0.84f, 0.65f},
    };
    const Detail rocks[] = {
        {0.16f, 0.12f, 1.2f}, {0.82f, 0.11f, 0.9f}, {0.10f, 0.35f, 0.8f},
        {0.86f, 0.42f, 1.1f}, {0.19f, 0.57f, 0.7f}, {0.78f, 0.71f, 0.6f},
        {0.30f, 0.90f, 0.4f}, {0.66f, 0.91f, 0.45f},
    };
    const Detail tufts[] = {
        {0.22f, 0.16f, 1.0f}, {0.81f, 0.25f, 1.0f}, {0.14f, 0.30f, 0.8f},
        {0.73f, 0.36f, 0.9f}, {0.27f, 0.48f, 0.9f}, {0.88f, 0.64f, 0.8f},
        {0.17f, 0.68f, 0.7f}, {0.70f, 0.83f, 0.6f}, {0.34f, 0.75f, 0.5f},
    };
    std::vector<Prop> result;
    for (const auto& tree : trees)
        result.push_back({FRAME_TREE, p(tree.x, tree.y), width * 0.043f * tree.scale});
    for (const auto& rock : rocks)
        result.push_back({FRAME_ROCK, p(rock.x, rock.y), width * 0.015f * rock.scale});
    for (const auto& tuft : tufts)
        result.push_back({FRAME_TUFT, p(tuft.x, tuft.y), width * 0.014f * tuft.scale});
    return result;
}

// 画一件装饰的矢量版：烘焙原稿与图集缺失时的回退都走它。
inline void drawProp(ax::DrawNode* art, const Prop& prop)
{
    const std::string frame = prop.frame;
    if (frame == FRAME_TREE) drawTree(art, prop.position, prop.size);
    else if (frame == FRAME_ROCK) drawRock(art, prop.position, prop.size);
    else drawTuft(art, prop.position, prop.size);
}

// 登记进图集的地面装饰帧。IconSheet 在构建登记表时调用。
std::vector<IconSheet::Entry> sheetEntries();

// 城墙外的静态地形。所有坐标按战场矩形归一化，随可见尺寸一起重画。
// 地面本体：底色、草地与裸土、道路和车辙、路边栅栏。树、石头、草丛另见 props()。
inline void drawGround(ax::DrawNode* art, const ax::Vec2& origin,
                       const ax::Size& visibleSize, float wallTop)
{
    const float width = visibleSize.width;
    const float depth = origin.y + visibleSize.height - wallTop;
    const auto p = [&](float x, float y) {
        return ax::Vec2(origin.x + width * x, wallTop + depth * y);
    };
    const auto poly = [&](std::initializer_list<ax::Vec2> points, const ax::Color4F& color) {
        art->drawSolidPoly(points.begin(), static_cast<int>(points.size()), color);
    };

    art->drawSolidRect(p(0.0f, 0.0f), p(1.0f, 1.0f),
                       ax::Color4F(0.34f, 0.41f, 0.30f, 1.0f));

    // 不规则草地与裸土让道路融入场景，同时留出两侧的刷怪空间。
    poly({p(0.00f, 0.03f), p(0.23f, 0.06f), p(0.29f, 0.27f),
          p(0.18f, 0.48f), p(0.00f, 0.40f)},
         ax::Color4F(0.39f, 0.47f, 0.33f, 1.0f));
    poly({p(0.75f, 0.15f), p(1.00f, 0.07f), p(1.00f, 0.49f),
          p(0.81f, 0.45f), p(0.72f, 0.31f)},
         ax::Color4F(0.38f, 0.45f, 0.32f, 1.0f));
    poly({p(0.00f, 0.68f), p(0.18f, 0.59f), p(0.33f, 0.80f),
          p(0.27f, 1.00f), p(0.00f, 1.00f)},
         ax::Color4F(0.31f, 0.39f, 0.29f, 1.0f));
    poly({p(0.77f, 0.61f), p(1.00f, 0.58f), p(1.00f, 1.00f),
          p(0.74f, 1.00f), p(0.69f, 0.79f)},
         ax::Color4F(0.32f, 0.40f, 0.29f, 1.0f));

    // 路向远处收窄，宽度与城门相接；两条车辙延续同一透视方向。
    poly({p(0.36f, 0.00f), p(0.64f, 0.00f), p(0.565f, 1.00f), p(0.435f, 1.00f)},
         ax::Color4F(0.39f, 0.38f, 0.29f, 1.0f));
    poly({p(0.39f, 0.00f), p(0.61f, 0.00f), p(0.55f, 1.00f), p(0.45f, 1.00f)},
         ax::Color4F(0.49f, 0.44f, 0.32f, 1.0f));
    poly({p(0.425f, 0.00f), p(0.435f, 0.00f), p(0.475f, 1.00f), p(0.471f, 1.00f)},
         ax::Color4F(0.42f, 0.37f, 0.27f, 0.75f));
    poly({p(0.565f, 0.00f), p(0.575f, 0.00f), p(0.529f, 1.00f), p(0.525f, 1.00f)},
         ax::Color4F(0.42f, 0.37f, 0.27f, 0.75f));
    poly({p(0.44f, 0.14f), p(0.55f, 0.19f), p(0.53f, 0.35f), p(0.47f, 0.31f)},
         ax::Color4F(0.54f, 0.48f, 0.35f, 0.5f));
    poly({p(0.48f, 0.58f), p(0.54f, 0.62f), p(0.52f, 0.76f), p(0.46f, 0.72f)},
         ax::Color4F(0.54f, 0.48f, 0.35f, 0.4f));

    // 靠边的旧栅栏只用于环境叙事，仍位于怪物节点下方。
    const ax::Color4F wood(0.31f, 0.26f, 0.18f, 1.0f);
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

// 完整的矢量版战场外景（地面 + 全部装饰），保留作参考与回退；运行时地面用 drawGround，装饰用精灵。
inline void drawExterior(ax::DrawNode* art, const ax::Vec2& origin,
                         const ax::Size& visibleSize, float wallTop)
{
    drawGround(art, origin, visibleSize, wallTop);
    for (const auto& prop : props(origin, visibleSize, wallTop))
        drawProp(art, prop);
}
}  // namespace battlefield_art

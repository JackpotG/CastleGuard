#include "Scene/CastleWallArt.h"

#include "Scene/ArtPen.h"

#include <algorithm>
#include <cmath>
#include <functional>

using namespace ax;

namespace castle_wall_art
{
namespace
{
constexpr float HALF_TILE = TILE_WIDTH * 0.5f;
constexpr float DRAW_X = HALF_TILE + TILE_OVERLAP;  // 砖带单块横向画到的范围
constexpr float MARGIN = 3.0f;                       // 烘焙格在包围盒外多留的抗锯齿余量

// ---- 调色板：沿用旧版城墙的冷灰石色，在此基础上加明暗层次 ----
const Color4F STONE(0.41f, 0.44f, 0.48f, 1.0f);
const Color4F MORTAR(0.28f, 0.32f, 0.35f, 1.0f);
const Color4F FOOT(0.32f, 0.37f, 0.39f, 1.0f);
const Color4F EDGE_DARK(0.25f, 0.30f, 0.33f, 1.0f);
const Color4F OUTLINE(0.24f, 0.31f, 0.35f, 1.0f);
const Color4F SLAB(0.50f, 0.50f, 0.55f, 1.0f);
const Color4F SLAB_SEAM(0.39f, 0.40f, 0.45f, 1.0f);
const Color4F COPING(0.66f, 0.67f, 0.69f, 1.0f);
const Color4F MERLON_FRONT(0.64f, 0.66f, 0.68f, 1.0f);
const Color4F MERLON_CAP(0.80f, 0.81f, 0.82f, 1.0f);
const Color4F BRASS(0.80f, 0.69f, 0.46f, 1.0f);
const Color4F WOOD(0.47f, 0.35f, 0.25f, 1.0f);
const Color4F IRON(0.24f, 0.25f, 0.28f, 1.0f);

Color4F tone(const Color4F& c, float k)
{
    return Color4F(std::min(1.0f, c.r * k), std::min(1.0f, c.g * k), std::min(1.0f, c.b * k), c.a);
}

// 稳定的伪随机：同一块石头每次烘焙颜色相同，砖带才能周期重复。
float hash01(int a, int b)
{
    unsigned value = static_cast<unsigned>(a) * 73856093u ^ static_cast<unsigned>(b) * 19349663u;
    value ^= value >> 13;
    value *= 0x5bd1e995u;
    value ^= value >> 15;
    return static_cast<float>(value & 0xffu) / 255.0f;
}

// 横向裁到砖带单块的画面范围，超出部分由相邻块覆盖。
void clippedRect(const ArtPen& pen, float x0, float y0, float x1, float y1, const Color4F& color)
{
    x0 = std::max(x0, -DRAW_X);
    x1 = std::min(x1, DRAW_X);
    if (x1 > x0) pen.rect(x0, y0, x1, y1, color);
}

// 一排按周期重复的块：starts 是一个周期内各块的起点（升序，砖带左缘为 0），块宽到下一个起点，环绕。
template <class Draw>
void periodicRow(const std::vector<float>& starts, Draw&& draw)
{
    for (int period = -1; period <= 1; ++period)
        for (size_t i = 0; i < starts.size(); ++i)
        {
            const float end = i + 1 < starts.size() ? starts[i + 1] : starts[0] + TILE_WIDTH;
            const float x0 = starts[i] + period * TILE_WIDTH - HALF_TILE;
            const float x1 = end + period * TILE_WIDTH - HALF_TILE;
            if (x1 < -DRAW_X || x0 > DRAW_X) continue;
            draw(static_cast<int>(i), x0, x1);
        }
}

// 一块带倒角的石头：高光在上，阴影在下。
void stoneBlock(const ArtPen& pen, float x0, float y0, float x1, float y1, const Color4F& body)
{
    clippedRect(pen, x0 + 0.8f, y0 + 0.8f, x1 - 0.8f, y1 - 0.8f, body);
    clippedRect(pen, x0 + 0.8f, y1 - 2.4f, x1 - 0.8f, y1 - 0.8f, tone(body, 1.14f));
    clippedRect(pen, x0 + 0.8f, y0 + 0.8f, x1 - 0.8f, y0 + 2.2f, tone(body, 0.82f));
}

// ---- 墙面：朝城内的立面，砖缝按 120 的周期重复 ----
void drawFace(const ArtPen& pen)
{
    const float y0 = -FACE_HEIGHT * 0.5f;
    const float y1 = FACE_HEIGHT * 0.5f;
    const float footTop = y0 + 13.0f;
    const float lipBottom = y1 - 5.0f;
    clippedRect(pen, -DRAW_X, y0, DRAW_X, y1, MORTAR);
    clippedRect(pen, -DRAW_X, y0, DRAW_X, footTop, FOOT);
    clippedRect(pen, -DRAW_X, footTop, DRAW_X, footTop + 1.6f, tone(FOOT, 1.4f));

    static const std::vector<std::vector<float>> courses = {{0, 44, 80}, {22, 74, 104}, {10, 58, 96}, {34, 70, 108}};
    const float courseBottom = footTop + 1.6f;
    const float courseHeight = (lipBottom - courseBottom) / static_cast<float>(courses.size());
    for (size_t c = 0; c < courses.size(); ++c)
    {
        const float cy0 = courseBottom + static_cast<float>(c) * courseHeight;
        periodicRow(courses[c], [&](int i, float x0, float x1) {
            stoneBlock(pen, x0, cy0, x1, cy0 + courseHeight, tone(STONE, 0.93f + 0.14f * hash01(static_cast<int>(c), i)));
        });
    }
    clippedRect(pen, -DRAW_X, lipBottom, DRAW_X, y1, EDGE_DARK);  // 墙顶出檐在墙面上投下的阴影
}

// ---- 步道：墙顶可以行走的平面，铺方石板 ----
void drawWalk(const ArtPen& pen)
{
    const float y0 = -WALK_HEIGHT * 0.5f;
    const float y1 = WALK_HEIGHT * 0.5f;
    const float copingTop = y0 + 7.0f;
    clippedRect(pen, -DRAW_X, y0, DRAW_X, y1, SLAB_SEAM);

    static const std::vector<std::vector<float>> rows = {{30, 90}, {0, 60}, {30, 90}, {0, 60}};
    const float rowBottom = copingTop + 1.6f;
    const float rowHeight = (y1 - rowBottom) / static_cast<float>(rows.size());
    for (size_t r = 0; r < rows.size(); ++r)
    {
        const float ry0 = rowBottom + static_cast<float>(r) * rowHeight;
        periodicRow(rows[r], [&](int i, float x0, float x1) {
            const Color4F body = tone(SLAB, 0.96f + 0.08f * hash01(static_cast<int>(r) + 7, i));
            clippedRect(pen, x0 + 0.7f, ry0 + 0.7f, x1 - 0.7f, ry0 + rowHeight - 0.7f, body);
            clippedRect(pen, x0 + 0.7f, ry0 + rowHeight - 2.0f, x1 - 0.7f, ry0 + rowHeight - 0.7f, tone(body, 1.08f));
        });
    }
    // 近端（城内一侧）的压顶石，远端（敌方一侧）墙垛投下的阴影
    clippedRect(pen, -DRAW_X, y0, DRAW_X, copingTop, COPING);
    clippedRect(pen, -DRAW_X, copingTop, DRAW_X, copingTop + 1.6f, EDGE_DARK);
    clippedRect(pen, -DRAW_X, y1 - 16.0f, DRAW_X, y1, Color4F(0.17f, 0.19f, 0.26f, 0.22f));
    clippedRect(pen, -DRAW_X, y1 - 7.0f, DRAW_X, y1, Color4F(0.17f, 0.19f, 0.26f, 0.26f));
}

// ---- 外侧墙垛（敌方一侧）：厚实的方垛，有正面、侧面和顶面 ----
void drawOuterMerlons(const ArtPen& pen)
{
    for (int k = 0; k < 3; ++k)
    {
        const float x0 = -HALF_TILE + 40.0f * static_cast<float>(k) + 5.0f;
        const float x1 = x0 + 30.0f;
        pen.rect(x0 + 2.0f, -12.0f, x1 + 2.0f, -10.0f, Color4F(0.17f, 0.19f, 0.26f, 0.35f));
        pen.rect(x0, -10.0f, x1, 4.0f, Color4F(0.62f, 0.62f, 0.67f, 1.0f));
        pen.rect(x1 - 5.0f, -10.0f, x1, 4.0f, Color4F(0.50f, 0.50f, 0.56f, 1.0f));
        pen.rect(x0, -10.0f, x1, -7.5f, Color4F(0.45f, 0.46f, 0.51f, 1.0f));
        pen.rect(x0, 4.0f, x1, 10.0f, Color4F(0.79f, 0.79f, 0.83f, 1.0f));
        pen.rect(x0, 4.0f, x1, 5.2f, Color4F(0.38f, 0.39f, 0.44f, 1.0f));
        pen.rect(x0 + 13.5f, -6.0f, x0 + 16.5f, 1.0f, Color4F(0.20f, 0.22f, 0.27f, 1.0f));  // 射孔
    }
}

// ---- 内侧墙垛（城内一侧）：连续的矮墙加方垛 ----
void drawInnerMerlons(const ArtPen& pen)
{
    clippedRect(pen, -DRAW_X, -15.0f, DRAW_X, -3.0f, Color4F(0.60f, 0.62f, 0.64f, 1.0f));
    clippedRect(pen, -DRAW_X, -5.0f, DRAW_X, -3.0f, Color4F(0.78f, 0.79f, 0.80f, 1.0f));
    clippedRect(pen, -DRAW_X, -15.0f, DRAW_X, -13.0f, Color4F(0.44f, 0.47f, 0.50f, 1.0f));
    for (int j = 0; j < 2; ++j)
    {
        const float x0 = -HALF_TILE + 60.0f * static_cast<float>(j) + 8.0f;
        const float x1 = x0 + 44.0f;
        pen.rect(x0, -3.0f, x1, 8.0f, MERLON_FRONT);
        pen.rect(x1 - 6.0f, -3.0f, x1, 8.0f, Color4F(0.54f, 0.56f, 0.58f, 1.0f));
        pen.rect(x0, 8.0f, x1, 15.0f, MERLON_CAP);
        pen.rect(x0, 8.0f, x1, 9.2f, Color4F(0.45f, 0.47f, 0.49f, 1.0f));
        pen.rect(x0 + 20.0f, -0.5f, x0 + 24.0f, 6.0f, Color4F(0.22f, 0.25f, 0.29f, 1.0f));  // 射孔
    }
}

// ---- 门楼（右半，左半由镜像得到）：城门上方凸出的石砌平台，下沿是一排挑石，顶上有垛口，正中是徽盾 ----
// 右半向左多画 SEAM_OVERLAP，和镜像出来的左半在中线处互相盖住，不露缝；所以所有图案都必须左右对称。
void drawBarbicanHalf(const ArtPen& pen)
{
    const float left = -SEAM_OVERLAP;
    const float half = BARBICAN_WIDTH * 0.5f;
    const float bottom = -BARBICAN_BELOW_FACE_TOP;
    const float capBottom = 12.0f;
    const float top = 22.0f;
    pen.rect(left, bottom, half, top, Color4F(0.34f, 0.39f, 0.42f, 1.0f));
    // 一排挑石：间距 38.4，以中线为对称轴，右半的中心在 19.2、57.6、96
    for (int i = 0; i < 3; ++i)
    {
        const float x0 = 19.2f + 38.4f * static_cast<float>(i) - 14.5f;
        pen.rect(x0, bottom + 0.5f, x0 + 29.0f, bottom + 17.0f, Color4F(0.61f, 0.64f, 0.66f, 1.0f));
        pen.rect(x0, bottom + 0.5f, x0 + 29.0f, bottom + 3.5f, Color4F(0.45f, 0.48f, 0.50f, 1.0f));
        pen.rect(x0 + 24.0f, bottom + 0.5f, x0 + 29.0f, bottom + 17.0f, Color4F(0.52f, 0.55f, 0.57f, 1.0f));
        pen.rect(x0 + 9.0f, bottom + 17.0f, x0 + 20.0f, capBottom - 1.0f, Color4F(0.18f, 0.21f, 0.23f, 0.55f));
    }
    pen.rect(left, capBottom, half, top, Color4F(0.70f, 0.72f, 0.72f, 1.0f));
    pen.rect(left, capBottom, half, capBottom + 1.8f, EDGE_DARK);
    pen.rect(left, top - 1.4f, half, top, Color4F(0.84f, 0.85f, 0.85f, 1.0f));
    // 垛口：全宽六个，右半是后三个
    const float mw = 24.0f;
    const float gap = (BARBICAN_WIDTH - 6.0f * mw) / 5.0f;
    for (int i = 3; i < 6; ++i)
    {
        const float x0 = -half + (mw + gap) * static_cast<float>(i);
        pen.rect(x0, top, x0 + mw, top + 9.0f, Color4F(0.61f, 0.64f, 0.66f, 1.0f));
        pen.rect(x0 + mw - 4.0f, top, x0 + mw, top + 9.0f, Color4F(0.50f, 0.53f, 0.55f, 1.0f));
        pen.rect(x0, top + 9.0f, x0 + mw, top + 14.0f, Color4F(0.80f, 0.81f, 0.82f, 1.0f));
    }
    pen.polyLine({Vec2(left, top), Vec2(half, top), Vec2(half, bottom), Vec2(left, bottom)}, false, OUTLINE, 2.5f);
    // 徽盾右半：红底金边，上面一座城塔的轮廓
    const Color4F red(0.63f, 0.17f, 0.15f, 1.0f);
    pen.poly({Vec2(left, -2), Vec2(8, -2), Vec2(8, 8), Vec2(0, 14), Vec2(left, 12.5f)}, red);
    pen.polyLine({Vec2(left, -2), Vec2(8, -2), Vec2(8, 8), Vec2(0, 14), Vec2(left, 12.5f)}, false, BRASS, 1.6f);
    pen.rect(left, 1.0f, 3.5f, 8.0f, BRASS);
    pen.rect(left, 8.0f, 1.2f, 10.0f, BRASS);
    pen.rect(2.0f, 8.0f, 4.5f, 10.0f, BRASS);
}

// ---- 角塔塔身：比墙面更暗的石砌立面，开一道射箭窗 ----
void drawTowerFace(const ArtPen& pen)
{
    const float half = TOWER_WIDTH * 0.5f;
    const float y0 = -TOWER_FACE_HEIGHT * 0.5f;
    const float y1 = TOWER_FACE_HEIGHT * 0.5f;
    const Color4F base(0.39f, 0.44f, 0.47f, 1.0f);
    pen.rect(-half, y0, half, y1, MORTAR);
    constexpr int COURSES = 6;
    const float plinth = 11.0f;
    const float lip = 5.0f;
    const float courseHeight = (TOWER_FACE_HEIGHT - plinth - lip) / static_cast<float>(COURSES);
    for (int c = 0; c < COURSES; ++c)
    {
        const float cy0 = y0 + plinth + courseHeight * static_cast<float>(c);
        const float offset = (c % 2 == 0) ? 0.0f : 19.0f;
        for (float x = -half - offset; x < half; x += 38.0f)
        {
            const float bx0 = std::max(x, -half);
            const float bx1 = std::min(x + 38.0f, half);
            if (bx1 - bx0 < 3.0f) continue;
            const Color4F body = tone(base, 0.93f + 0.14f * hash01(c + 31, static_cast<int>((x + 100.0f) / 19.0f)));
            pen.rect(bx0 + 0.8f, cy0 + 0.8f, bx1 - 0.8f, cy0 + courseHeight - 0.8f, body);
            pen.rect(bx0 + 0.8f, cy0 + courseHeight - 2.4f, bx1 - 0.8f, cy0 + courseHeight - 0.8f, tone(body, 1.14f));
            pen.rect(bx0 + 0.8f, cy0 + 0.8f, bx1 - 0.8f, cy0 + 2.2f, tone(body, 0.82f));
        }
    }
    pen.rect(-half, y0, half, y0 + plinth, Color4F(0.30f, 0.35f, 0.38f, 1.0f));
    pen.rect(-half, y0 + plinth, half, y0 + plinth + 1.6f, tone(FOOT, 1.4f));
    pen.rect(-half, y1 - lip, half, y1, EDGE_DARK);
    pen.rect(-half, y0, -half + 5.0f, y1, Color4F(0.17f, 0.20f, 0.23f, 0.22f));  // 转角处的暗面
    pen.rect(half - 5.0f, y0, half, y1, Color4F(0.17f, 0.20f, 0.23f, 0.22f));
    // 射箭窗：深色窗洞，上缘一块过梁，下缘出台
    pen.rect(-5.0f, 8.0f, 5.0f, 42.0f, Color4F(0.52f, 0.56f, 0.58f, 1.0f));
    pen.rect(-3.0f, 10.0f, 3.0f, 40.0f, Color4F(0.11f, 0.14f, 0.15f, 1.0f));
    pen.rect(-7.0f, 42.0f, 7.0f, 45.0f, Color4F(0.62f, 0.65f, 0.66f, 1.0f));
    pen.rect(-7.0f, 6.0f, 7.0f, 8.0f, Color4F(0.36f, 0.41f, 0.44f, 1.0f));
    pen.outline(-half, y0, half, y1, OUTLINE, 3.0f);
}

// ---- 角塔平台：塔顶的石板地面，远端一排垛口，两侧压顶 ----
void drawTowerDeck(const ArtPen& pen)
{
    const float half = TOWER_WIDTH * 0.5f;
    const float y0 = -WALK_HEIGHT * 0.5f;
    const float y1 = WALK_HEIGHT * 0.5f;
    pen.rect(-half, y0, half, y1, SLAB_SEAM);
    constexpr int ROWS = 4;
    const float rowHeight = WALK_HEIGHT / ROWS;
    for (int r = 0; r < ROWS; ++r)
    {
        const float ry0 = y0 + rowHeight * static_cast<float>(r);
        const float offset = (r % 2 == 0) ? 0.0f : 19.0f;
        for (float x = -half - offset; x < half; x += 38.0f)
        {
            const float bx0 = std::max(x, -half);
            const float bx1 = std::min(x + 38.0f, half);
            if (bx1 - bx0 < 3.0f) continue;
            const Color4F body = tone(Color4F(0.57f, 0.59f, 0.60f, 1.0f), 0.96f + 0.08f * hash01(r + 91, static_cast<int>((x + 100.0f) / 19.0f)));
            pen.rect(bx0 + 0.7f, ry0 + 0.7f, bx1 - 0.7f, ry0 + rowHeight - 0.7f, body);
            pen.rect(bx0 + 0.7f, ry0 + rowHeight - 2.0f, bx1 - 0.7f, ry0 + rowHeight - 0.7f, tone(body, 1.08f));
        }
    }
    pen.rect(-half, y0, -half + 6.0f, y1, COPING);
    pen.rect(half - 6.0f, y0, half, y1, COPING);
    pen.rect(-half + 6.0f, y0, -half + 7.6f, y1, EDGE_DARK);
    pen.rect(half - 7.6f, y0, half - 6.0f, y1, EDGE_DARK);
    // 远端垛口：四个方垛
    const float mw = 13.0f;
    const float gap = (TOWER_WIDTH - 4.0f * mw) / 3.0f;
    for (int i = 0; i < 4; ++i)
    {
        const float x0 = -half + (mw + gap) * static_cast<float>(i);
        pen.rect(x0, y1 - 6.0f, x0 + mw, y1 + 9.0f, Color4F(0.62f, 0.62f, 0.67f, 1.0f));
        pen.rect(x0 + mw - 4.0f, y1 - 6.0f, x0 + mw, y1 + 9.0f, Color4F(0.50f, 0.50f, 0.56f, 1.0f));
        pen.rect(x0, y1 + 9.0f, x0 + mw, y1 + 16.0f, Color4F(0.79f, 0.79f, 0.83f, 1.0f));
        pen.rect(x0 + 5.0f, y1 - 2.0f, x0 + 8.0f, y1 + 6.0f, Color4F(0.20f, 0.22f, 0.27f, 1.0f));
    }
    pen.outline(-half, y0, half, y1, OUTLINE, 3.0f);
}

// ---- 城门（右半，左半由镜像得到）：石拱框、包铁木门、吊起的闸栅，火把托架（火焰是独立的动画精灵） ----
// 右半向左多画 SEAM_OVERLAP，和镜像出来的左半在中线处互相盖住；所以所有图案都必须左右对称。
void drawGateHalf(const ArtPen& pen)
{
    const float left = -SEAM_OVERLAP;
    const float y0 = -FACE_HEIGHT * 0.5f;
    const float y1 = FACE_HEIGHT * 0.5f;
    const float open = GATE_OPENING_WIDTH * 0.5f;
    const float frame = open + 7.0f;
    pen.rect(left, y0, frame, y1, Color4F(0.57f, 0.59f, 0.60f, 1.0f));
    for (float y = y0 + 12.0f; y < y1; y += 17.0f)  // 门框石块的横缝
        pen.rect(open, y, frame, y + 1.2f, Color4F(0.38f, 0.42f, 0.45f, 1.0f));
    pen.rect(left, y0, open, y1, Color4F(0.13f, 0.16f, 0.17f, 1.0f));

    // 闸栅：吊在门洞上半部，下沿是尖刺；竖条以中线为对称轴
    const float gateY = y0 + 58.0f;
    for (float x = 7.5f; x < open - 2.0f; x += 15.0f)
    {
        pen.rect(x - 1.6f, gateY, x + 1.6f, y1, Color4F(0.32f, 0.34f, 0.37f, 1.0f));
        pen.poly({Vec2(x - 2.6f, gateY), Vec2(x + 2.6f, gateY), Vec2(x, gateY - 8.0f)}, Color4F(0.40f, 0.42f, 0.45f, 1.0f));
    }
    pen.rect(left, gateY + 6.0f, open, gateY + 9.0f, Color4F(0.32f, 0.34f, 0.37f, 1.0f));
    pen.rect(left, gateY + 19.0f, open, gateY + 22.0f, Color4F(0.32f, 0.34f, 0.37f, 1.0f));

    // 木门右扇
    const float doorTop = y0 + 54.0f;
    const float lo = 2.0f;
    const float hi = open - 4.0f;
    pen.poly({Vec2(lo, y0), Vec2(hi, y0), Vec2(hi, doorTop - 6.0f), Vec2(hi - 5.0f, doorTop), Vec2(lo, doorTop),
              Vec2(lo, doorTop - 6.0f)},
             WOOD);
    for (float x = lo + 9.0f; x < hi - 2.0f; x += 9.0f)
        pen.rect(x, y0, x + 1.2f, doorTop - 1.0f, Color4F(0.32f, 0.23f, 0.16f, 1.0f));
    pen.rect(lo, y0, hi, y0 + 3.0f, Color4F(0.30f, 0.21f, 0.15f, 1.0f));
    for (const float strapY : {y0 + 13.0f, y0 + 36.0f})  // 铁箍和铜钉
    {
        pen.rect(lo, strapY, hi, strapY + 5.0f, IRON);
        for (float x = lo + 5.0f; x < hi - 2.0f; x += 13.0f) pen.circle(x, strapY + 2.5f, 1.5f, BRASS, 8);
    }
    pen.circle(11.0f, y0 + 25.0f, 3.2f, BRASS, 10);
    pen.circle(11.0f, y0 + 25.0f, 1.4f, Color4F(0.30f, 0.21f, 0.15f, 1.0f), 8);
    pen.rect(left, y0, 2.0f, doorTop, Color4F(0.10f, 0.12f, 0.13f, 1.0f));  // 两扇门之间的缝

    // 门框外沿的描边：上、右、下三边（中线一侧由另一半接上）
    pen.polyLine({Vec2(left, y1), Vec2(frame, y1), Vec2(frame, y0), Vec2(left, y0)}, false, OUTLINE, 2.5f);

    // 火把托架：铁托、杯口（火焰精灵坐在杯口上方）
    const float cx = TORCH_OFFSET_X;
    const float cupY = y0 + TORCH_HEIGHT_ABOVE_BASE;
    pen.rect(cx - 2.0f, cupY - 14.0f, cx + 2.0f, cupY, IRON);
    pen.poly({Vec2(cx - 6.0f, cupY), Vec2(cx + 6.0f, cupY), Vec2(cx + 4.0f, cupY - 6.0f), Vec2(cx - 4.0f, cupY - 6.0f)}, IRON);
    pen.rect(cx - 6.0f, cupY, cx + 6.0f, cupY + 1.6f, Color4F(0.55f, 0.40f, 0.20f, 1.0f));
    pen.rect(cx - 5.0f, y0 + 4.0f, cx + 5.0f, y0 + 7.0f, IRON);  // 墙脚的固定铁板
}

// ---- 铭牌：钉在墙上的小铜框木牌，数字由文字节点盖在上面 ----
void drawPlaque(const ArtPen& pen)
{
    const float hw = PLAQUE_WIDTH * 0.5f;
    const float hh = PLAQUE_HEIGHT * 0.5f;
    pen.rect(-hw, -hh, hw, hh, Color4F(0.24f, 0.30f, 0.32f, 1.0f));
    pen.rect(-hw + 3.0f, -hh + 3.0f, hw - 3.0f, hh - 3.0f, Color4F(0.28f, 0.34f, 0.36f, 1.0f));
    pen.outline(-hw, -hh, hw, hh, Color4F(0.77f, 0.69f, 0.48f, 1.0f), 2.5f);
    pen.outline(-hw + 4.0f, -hh + 4.0f, hw - 4.0f, hh - 4.0f, Color4F(0.77f, 0.69f, 0.48f, 0.45f), 1.0f);
    for (const float dx : {-hw + 7.0f, hw - 7.0f}) pen.circle(dx, 0.0f, 2.0f, Color4F(0.77f, 0.69f, 0.48f, 1.0f), 12);
}

// ---- 弓座：墙顶中央放弓的石台（原点在台座底边中心） ----
void drawBowStation(const ArtPen& pen)
{
    const float half = BOW_STATION_HALF_WIDTH;
    pen.rect(-half, -3.0f, half, 2.0f, Color4F(0.29f, 0.32f, 0.34f, 0.55f));
    pen.rect(-40.0f, 0.0f, 40.0f, 14.0f, Color4F(0.36f, 0.40f, 0.42f, 1.0f));
    for (const float x : {-27.0f, 27.0f}) pen.rect(x - 0.6f, 0.0f, x + 0.6f, 14.0f, Color4F(0.27f, 0.31f, 0.33f, 1.0f));
    pen.rect(-40.0f, 0.0f, 40.0f, 2.5f, Color4F(0.30f, 0.34f, 0.36f, 1.0f));
    pen.poly({Vec2(-40, 14), Vec2(40, 14), Vec2(31, 28), Vec2(-31, 28)}, Color4F(0.63f, 0.65f, 0.64f, 1.0f));
    pen.line(-40.0f, 14.0f, 40.0f, 14.0f, Color4F(0.74f, 0.75f, 0.72f, 1.0f), 2.0f);
    pen.line(0.0f, 1.0f, 0.0f, 13.0f, Color4F(0.29f, 0.33f, 0.35f, 1.0f), 2.0f);
    pen.circle(0.0f, 24.0f, 8.0f, Color4F(0.66f, 0.50f, 0.26f, 1.0f), 18);
    pen.circle(0.0f, 24.0f, 3.0f, Color4F(0.27f, 0.29f, 0.28f, 1.0f), 12);
}

// 登记一帧：content 是图形包围盒（原稿坐标），格子以它的中心为中心；
// 显示时节点原点就是原稿坐标的原点（pivot = 原点相对格子中心的位置）。
IconSheet::Entry entry(const char* frame, const Rect& content, float bake, void (*art)(const ArtPen&))
{
    const Vec2 center = artCenter(content);
    IconSheet::Entry result;
    result.frame = frame;
    result.halfX = content.size.width * 0.5f + MARGIN;
    result.half = content.size.height * 0.5f + MARGIN;
    result.pivot = -center;
    result.bake = bake;
    result.draw = [art, center](DrawNode* node, const Color4F&) { art(ArtPen(node, -center)); };
    return result;
}
}  // namespace

int tileCount(float width)
{
    return std::max(1, static_cast<int>(std::lround(width / TILE_WIDTH)));
}

std::vector<IconSheet::Entry> sheetEntries()
{
    const float barbicanHalf = BARBICAN_WIDTH * 0.5f + 1.5f;
    const float towerHalf = TOWER_WIDTH * 0.5f + 1.5f;
    const float gateRight = TORCH_OFFSET_X + 8.0f;
    return {
        entry(FRAME_FACE, Rect(-DRAW_X, -FACE_HEIGHT * 0.5f, DRAW_X * 2, FACE_HEIGHT), 1.5f, drawFace),
        entry(FRAME_WALK, Rect(-DRAW_X, -WALK_HEIGHT * 0.5f, DRAW_X * 2, WALK_HEIGHT), 1.5f, drawWalk),
        entry(FRAME_MERLON_OUTER, Rect(-HALF_TILE + 5.0f, -12.0f, 112.0f, 22.0f), 2.0f, drawOuterMerlons),
        entry(FRAME_MERLON_INNER, Rect(-DRAW_X, -15.0f, DRAW_X * 2, 30.0f), 2.0f, drawInnerMerlons),
        entry(FRAME_BARBICAN_HALF,
              Rect(-SEAM_OVERLAP, -BARBICAN_BELOW_FACE_TOP - 1.5f, barbicanHalf + SEAM_OVERLAP,
                   BARBICAN_BELOW_FACE_TOP + BARBICAN_ABOVE_FACE_TOP + 3.0f),
              2.0f, drawBarbicanHalf),
        entry(FRAME_TOWER_FACE, Rect(-towerHalf, -TOWER_FACE_HEIGHT * 0.5f - 1.5f, towerHalf * 2, TOWER_FACE_HEIGHT + 3.0f),
              1.5f, drawTowerFace),
        entry(FRAME_TOWER_DECK, Rect(-towerHalf, -WALK_HEIGHT * 0.5f - 1.5f, towerHalf * 2, WALK_HEIGHT + 16.0f + 3.0f),
              1.5f, drawTowerDeck),
        entry(FRAME_GATE_HALF, Rect(-SEAM_OVERLAP, -FACE_HEIGHT * 0.5f - 1.5f, gateRight + SEAM_OVERLAP, FACE_HEIGHT + 3.0f),
              2.0f, drawGateHalf),
        entry(FRAME_PLAQUE, Rect(-PLAQUE_WIDTH * 0.5f - 1.5f, -PLAQUE_HEIGHT * 0.5f - 1.5f, PLAQUE_WIDTH + 3.0f, PLAQUE_HEIGHT + 3.0f),
              2.0f, drawPlaque),
        entry(FRAME_BOW_STATION, Rect(-BOW_STATION_HALF_WIDTH, -3.0f, BOW_STATION_HALF_WIDTH * 2, 35.0f), 2.0f, drawBowStation),
    };
}
}  // namespace castle_wall_art

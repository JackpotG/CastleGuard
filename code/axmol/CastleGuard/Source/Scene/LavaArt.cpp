#include "Scene/LavaArt.h"

#include "Scene/ArtPen.h"
#include "Scene/WallFacilityArt.h"

#include <algorithm>
#include <cmath>

using namespace ax;

namespace lava_art
{
namespace
{
constexpr float MARGIN = 3.0f;
constexpr float PI = 3.14159265f;

// 配色沿用城墙火盆的火焰：深橙、亮橙、鹅黄、近白，再加上岩壳的暗红。
const Color4F HOT_ORANGE(1.00f, 0.60f, 0.15f, 1.0f);
const Color4F HOT_YELLOW(1.00f, 0.80f, 0.28f, 1.0f);
const Color4F HOT_WHITE(1.00f, 0.95f, 0.68f, 1.0f);
const Color4F CRUST_DARK(0.17f, 0.06f, 0.05f, 1.0f);
const Color4F CRUST_LIGHT(0.29f, 0.10f, 0.07f, 1.0f);
const Color4F BASALT(0.19f, 0.14f, 0.12f, 1.0f);
const Color4F BASALT_LIGHT(0.33f, 0.26f, 0.21f, 1.0f);
const Color4F BASALT_SHADE(0.12f, 0.09f, 0.09f, 1.0f);

// ---------------------------------------------------------------------------
// 流纹：沿一条弯曲中线、两头收尖的光带，由外到内三层（橙、黄、近白的细芯）。
// ---------------------------------------------------------------------------
struct StrandSpec
{
    float length;     // 名义长度
    float radius;     // 最宽处的半宽（外层）
    float amplitude;  // 中线起伏的幅度
    float cycles;     // 中线在长度内起伏几个来回
};
const StrandSpec STRANDS[3] = {{150.0f, 6.5f, 3.0f, 1.25f}, {100.0f, 5.0f, 2.0f, 1.0f}, {124.0f, 5.5f, 4.0f, 1.6f}};

void drawStrand(DrawNode* node, const Vec2& o, const StrandSpec& spec)
{
    constexpr int SEGMENTS = 16;
    Vec2 center[SEGMENTS + 1];
    float radius[SEGMENTS + 1];
    for (int i = 0; i <= SEGMENTS; ++i)
    {
        const float t = static_cast<float>(i) / SEGMENTS;
        center[i] = o + Vec2(-spec.length * 0.5f + spec.length * t, spec.amplitude * std::sin(2.0f * PI * spec.cycles * t));
        radius[i] = spec.radius * std::pow(std::sin(PI * t), 0.7f);
    }
    struct Layer { float scale; Color4F color; };
    const Layer layers[] = {{1.0f, HOT_ORANGE}, {0.62f, HOT_YELLOW}, {0.26f, HOT_WHITE}};
    for (const auto& layer : layers)
        for (int i = 0; i < SEGMENTS; ++i)
        {
            const float r = std::max(0.15f, (radius[i] + radius[i + 1]) * 0.5f * layer.scale);
            node->drawSegment(center[i], center[i + 1], r, layer.color);
        }
}

Rect strandBounds(const StrandSpec& spec)
{
    const float half = spec.amplitude + spec.radius;
    return Rect(-spec.length * 0.5f, -half, spec.length, half * 2.0f);
}

// ---------------------------------------------------------------------------
// 浮渣：一块不规则的暗壳，边缘一圈亮橙（岩浆从缝里透出来），上面几道发光的裂纹。
// ---------------------------------------------------------------------------
struct CrustSpec
{
    float rx, ry;
    float jitter[9];  // 九个角上的半径系数，决定轮廓的凹凸
};
const CrustSpec CRUSTS[3] = {
    {26.0f, 15.0f, {1.00f, 0.88f, 0.96f, 0.80f, 1.00f, 0.90f, 0.97f, 0.82f, 0.94f}},
    {34.0f, 18.0f, {0.92f, 1.00f, 0.85f, 0.96f, 0.90f, 1.00f, 0.84f, 0.95f, 0.88f}},
    {18.0f, 12.0f, {1.00f, 0.90f, 0.82f, 0.98f, 0.88f, 1.00f, 0.86f, 0.94f, 0.92f}},
};
constexpr float CRUST_RIM = 1.14f;

// 以 center 为中心、按 scale 缩放轮廓，铺成三角扇（轮廓是星形，扇形填充没有问题）。
void fillCrust(DrawNode* node, const CrustSpec& spec, const Vec2& center, float scale, const Color4F& color)
{
    constexpr int N = 9;
    Vec2 ring[N];
    for (int i = 0; i < N; ++i)
    {
        const float angle = 2.0f * PI * static_cast<float>(i) / N + 0.35f;
        ring[i] = center + Vec2(std::cos(angle) * spec.rx * spec.jitter[i], std::sin(angle) * spec.ry * spec.jitter[i]) * scale;
    }
    for (int i = 0; i < N; ++i) node->drawTriangle(center, ring[i], ring[(i + 1) % N], color);
}

void drawCrust(DrawNode* node, const Vec2& o, const CrustSpec& spec)
{
    fillCrust(node, spec, o, CRUST_RIM, Color4F(1.00f, 0.68f, 0.18f, 1.0f));
    fillCrust(node, spec, o, 1.0f, CRUST_DARK);
    fillCrust(node, spec, o + Vec2(-spec.rx * 0.05f, spec.ry * 0.12f), 0.66f, CRUST_LIGHT);
    const Color4F crack(1.00f, 0.52f, 0.12f, 1.0f);
    node->drawLine(o + Vec2(-spec.rx * 0.78f, -spec.ry * 0.10f), o + Vec2(-spec.rx * 0.30f, spec.ry * 0.05f), crack, 1.2f);
    node->drawLine(o + Vec2(-spec.rx * 0.30f, spec.ry * 0.05f), o + Vec2(spec.rx * 0.10f, -spec.ry * 0.28f), crack, 1.2f);
    node->drawLine(o + Vec2(spec.rx * 0.30f, spec.ry * 0.40f), o + Vec2(spec.rx * 0.72f, spec.ry * 0.10f), crack, 1.2f);
}

Rect crustBounds(const CrustSpec& spec)
{
    return Rect(-spec.rx * 1.16f, -spec.ry * 1.16f, spec.rx * 2.32f, spec.ry * 2.32f);
}

// ---------------------------------------------------------------------------
// 岸石：三面（顶面亮、正面深、右侧最暗）的玄武岩块，底边一线暖光（离岩浆最近的一侧）。
// ---------------------------------------------------------------------------
struct RockSpec
{
    std::vector<Vec2> body, top, shade;
    Rect bounds;
};

const RockSpec& rockSpec(int index)
{
    static const RockSpec specs[3] = {
        {{{-19, -9}, {-14, 5}, {-4, 12}, {9, 11}, {19, 3}, {17, -9}},
         {{-14, 5}, {-4, 12}, {9, 11}, {4, 3}, {-8, 1}},
         {{9, 11}, {19, 3}, {17, -9}, {8, -9}, {11, 0}},
         Rect(-20.5f, -10.5f, 41.0f, 24.0f)},
        {{{-10, -9}, {-12, 2}, {-4, 11}, {6, 10}, {12, 1}, {9, -9}},
         {{-12, 2}, {-4, 11}, {6, 10}, {1, 2}, {-6, 0}},
         {{6, 10}, {12, 1}, {9, -9}, {3, -9}, {5, 1}},
         Rect(-13.5f, -10.5f, 27.0f, 23.0f)},
        {{{-8, -6}, {-7, 3}, {1, 7}, {8, 2}, {7, -6}},
         {{-7, 3}, {1, 7}, {8, 2}, {1, 0}},
         {{8, 2}, {7, -6}, {3, -6}, {4, 0}},
         Rect(-9.5f, -7.5f, 19.0f, 15.5f)},
    };
    return specs[std::clamp(index, 0, 2)];
}

void fillPoly(DrawNode* node, const Vec2& o, const std::vector<Vec2>& points, const Color4F& color)
{
    std::vector<Vec2> shifted;
    shifted.reserve(points.size());
    for (const auto& point : points) shifted.push_back(point + o);
    node->drawSolidPoly(shifted.data(), static_cast<int>(shifted.size()), color);
}

void drawRock(DrawNode* node, const Vec2& o, int index)
{
    const auto& spec = rockSpec(index);
    fillPoly(node, o, spec.body, BASALT);
    fillPoly(node, o, spec.top, BASALT_LIGHT);
    fillPoly(node, o, spec.shade, BASALT_SHADE);
    // 暖光：底边内侧一线橙红，岩壁被岩浆映亮。
    const float left = spec.bounds.getMinX() + 1.5f;
    const float right = spec.bounds.getMaxX() - 1.5f;
    const float y = spec.bounds.getMinY() + 2.0f;
    node->drawLine(o + Vec2(left, y), o + Vec2(right, y), Color4F(0.98f, 0.42f, 0.10f, 1.0f), 2.0f);
}

// ---------------------------------------------------------------------------
// 气泡、破裂、火星、柔光。
// ---------------------------------------------------------------------------
void drawBubble(DrawNode* node, const Vec2& o)
{
    node->drawSolidCircle(o, 10.0f, 0.0f, 20, Color4F(0.70f, 0.16f, 0.05f, 1.0f));
    node->drawSolidCircle(o, 8.6f, 0.0f, 20, Color4F(1.00f, 0.70f, 0.18f, 1.0f));
    node->drawSolidCircle(o + Vec2(-0.8f, 0.8f), 6.0f, 0.0f, 18, Color4F(1.00f, 0.84f, 0.38f, 1.0f));
    node->drawSolidCircle(o + Vec2(-3.0f, 3.4f), 2.4f, 0.0f, 10, Color4F(1.00f, 0.97f, 0.78f, 1.0f));
}

void drawPop(DrawNode* node, const Vec2& o)
{
    constexpr int N = 20;
    Vec2 outer[N], inner[N];
    for (int i = 0; i < N; ++i)
    {
        const float angle = 2.0f * PI * static_cast<float>(i) / N;
        outer[i] = o + Vec2(std::cos(angle), std::sin(angle)) * 13.0f;
        inner[i] = o + Vec2(std::cos(angle), std::sin(angle)) * 8.0f;
    }
    node->drawPoly(outer, N, true, HOT_YELLOW, 3.0f);
    node->drawPoly(inner, N, true, Color4F(1.00f, 0.60f, 0.16f, 1.0f), 2.0f);
    for (int i = 0; i < 6; ++i)
    {
        const float angle = 2.0f * PI * (static_cast<float>(i) + 0.5f) / 6.0f;
        node->drawSolidCircle(o + Vec2(std::cos(angle), std::sin(angle)) * 16.5f, 2.2f, 0.0f, 8, Color4F(1.00f, 0.75f, 0.25f, 1.0f));
    }
}

void drawEmber(DrawNode* node, const Vec2& o)
{
    node->drawSolidCircle(o, 5.0f, 0.0f, 12, Color4F(1.00f, 0.55f, 0.15f, 0.45f));
    node->drawSolidCircle(o, 2.3f, 0.0f, 10, Color4F(1.00f, 0.92f, 0.55f, 1.0f));
}

// 白色柔光圆：同心圆叠出由外向内渐亮，显示时着色。
void drawGlow(DrawNode* node, const Color4F& tint)
{
    constexpr int RINGS = 12;
    for (int i = 0; i < RINGS; ++i)
        node->drawSolidCircle(Vec2::ZERO, GLOW_REFERENCE * (1.0f - static_cast<float>(i) / RINGS), 0.0f, 32,
                              Color4F(tint.r, tint.g, tint.b, 0.07f));
}

// 把一件部件登记成图集帧：content 是图形包围盒（相对原稿原点），格子以包围盒中心为中心。
using Art = std::function<void(DrawNode*, const Vec2& offset)>;
IconSheet::Entry makeEntry(const char* frame, const Rect& content, Art art)
{
    const Vec2 center = artCenter(content);
    IconSheet::Entry result;
    result.frame = frame;
    result.halfX = content.size.width * 0.5f + MARGIN;
    result.half = content.size.height * 0.5f + MARGIN;
    result.pivot = -center;
    result.page = IconSheet::PAGE_FIELD;
    // 原稿以名义原点书写，烘焙格以包围盒中心为原点：所有坐标平移 -center，pivot 再把名义原点放回节点原点。
    result.draw = [art, center](DrawNode* node, const Color4F&) { art(node, -center); };
    return result;
}
}  // namespace

void drawBody(DrawNode* node, float width, float height)
{
    if (width <= 0.0f || height <= 0.0f) return;
    const float crust = std::min(5.0f, height * 0.12f);
    const float floor = std::min(2.0f, height * 0.05f);

    // 暗色岩壳打底，岩浆面嵌在里面，四周留出一圈壳。
    node->drawSolidRect(Vec2(0.0f, 0.0f), Vec2(width, height), Color4F(0.20f, 0.06f, 0.04f, 1.0f));

    const float x0 = crust, x1 = width - crust;
    const float y0 = floor, y1 = height - crust;
    if (x1 <= x0 || y1 <= y0) return;
    const float mid = y0 + (y1 - y0) * 0.55f;
    const Color4F edgeLow(0.62f, 0.14f, 0.05f, 1.0f);   // 贴着城墙的一侧：暗一些，像被墙影压住
    const Color4F core(1.00f, 0.60f, 0.15f, 1.0f);      // 中间最亮
    const Color4F edgeHigh(0.72f, 0.18f, 0.06f, 1.0f);  // 靠外沿的一侧：冷却发暗
    // 横向的明暗：七个分界点，相邻列之间平滑过渡，让岩浆面不是一整块匀色。
    const float brightness[7] = {0.94f, 1.04f, 0.97f, 1.07f, 0.95f, 1.03f, 0.98f};
    const auto shade = [](const Color4F& color, float b) {
        return Color4F(std::min(1.0f, color.r * b), std::min(1.0f, color.g * b), std::min(1.0f, color.b * b), 1.0f);
    };
    const auto quad = [&](float xa, float xb, float ya, float yb, const Color4F& ca, const Color4F& cb, float ba, float bb) {
        const Vec2 corners[4] = {Vec2(xa, ya), Vec2(xb, ya), Vec2(xb, yb), Vec2(xa, yb)};
        const Color4F colors[4] = {shade(ca, ba), shade(ca, bb), shade(cb, bb), shade(cb, ba)};
        const Vec2 first[3] = {corners[0], corners[1], corners[2]};
        const Color4F firstColors[3] = {colors[0], colors[1], colors[2]};
        const Vec2 second[3] = {corners[0], corners[2], corners[3]};
        const Color4F secondColors[3] = {colors[0], colors[2], colors[3]};
        node->drawColoredTriangle(first, firstColors);
        node->drawColoredTriangle(second, secondColors);
    };
    for (int column = 0; column < 6; ++column)
    {
        const float xa = x0 + (x1 - x0) * static_cast<float>(column) / 6.0f;
        const float xb = x0 + (x1 - x0) * static_cast<float>(column + 1) / 6.0f;
        quad(xa, xb, y0, mid, edgeLow, core, brightness[column], brightness[column + 1]);
        quad(xa, xb, mid, y1, core, edgeHigh, brightness[column], brightness[column + 1]);
    }
}

std::vector<IconSheet::Entry> sheetEntries()
{
    std::vector<IconSheet::Entry> result;
    for (int i = 0; i < 3; ++i)
    {
        result.push_back(makeEntry(FRAME_FLOW[i], strandBounds(STRANDS[i]),
                                   [i](DrawNode* node, const Vec2& o) { drawStrand(node, o, STRANDS[i]); }));
        result.push_back(makeEntry(FRAME_CRUST[i], crustBounds(CRUSTS[i]),
                                   [i](DrawNode* node, const Vec2& o) { drawCrust(node, o, CRUSTS[i]); }));
        result.push_back(makeEntry(FRAME_ROCK[i], rockSpec(i).bounds,
                                   [i](DrawNode* node, const Vec2& o) { drawRock(node, o, i); }));
    }
    result.push_back(makeEntry(FRAME_BUBBLE, Rect(-10.5f, -10.5f, 21.0f, 21.0f), drawBubble));
    result.push_back(makeEntry(FRAME_POP, Rect(-19.5f, -19.5f, 39.0f, 39.0f), drawPop));
    result.push_back(makeEntry(FRAME_EMBER, Rect(-5.5f, -5.5f, 11.0f, 11.0f), drawEmber));
    // 与城墙火盆同一份火焰原稿（facility/flame），包围盒同火盆那一帧。
    result.push_back(makeEntry(FRAME_FLAME, Rect(-11.0f, -0.5f, 22.0f, 33.0f),
                               [](DrawNode* node, const Vec2& o) { wall_facility_art::drawFlameShape(node, o); }));

    IconSheet::Entry glow;
    glow.frame = FRAME_GLOW;
    glow.half = GLOW_REFERENCE + MARGIN;
    glow.reference = GLOW_REFERENCE;
    glow.tinted = true;
    glow.bake = 1.0f;  // 柔光没有细节，按 1 倍烘焙省面积
    glow.draw = drawGlow;
    glow.page = IconSheet::PAGE_FIELD;
    result.push_back(std::move(glow));
    return result;
}
}  // namespace lava_art

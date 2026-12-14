#include "Scene/LavaArt.h"

#include "Scene/ArtPen.h"
#include "Scene/WallFacilityArt.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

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

namespace
{
constexpr float EDGE_DIP_MAX = 10.0f;
constexpr float EDGE_DIP_RATIO = 0.09f;
constexpr float EDGE_BULGE_MAX = 6.0f;
constexpr float EDGE_BULGE_RATIO = 0.05f;
constexpr float EDGE_STEP = 16.0f;  // 前沿一段一段折线的横向步长

Color4F shaded(const Color4F& color, float brightness)
{
    return Color4F(std::min(1.0f, color.r * brightness), std::min(1.0f, color.g * brightness),
                   std::min(1.0f, color.b * brightness), color.a);
}

// 竖直渐变的四边形：下沿 lowA/lowB，上沿 highA/highB，上下沿各自的高度可以不同（梯形）。
void gradientQuad(DrawNode* node, float xa, float xb, float yLowA, float yLowB, float yHighA, float yHighB,
                  const Color4F& lowA, const Color4F& lowB, const Color4F& highA, const Color4F& highB)
{
    const Vec2 first[3] = {Vec2(xa, yLowA), Vec2(xb, yLowB), Vec2(xb, yHighB)};
    const Color4F firstColors[3] = {lowA, lowB, highB};
    const Vec2 second[3] = {Vec2(xa, yLowA), Vec2(xb, yHighB), Vec2(xa, yHighA)};
    const Color4F secondColors[3] = {lowA, highB, highA};
    node->drawColoredTriangle(first, firstColors);
    node->drawColoredTriangle(second, secondColors);
}

// 很小的确定性随机数，决定裂缝的位置、长短和拐弯；同样的带尺寸每次画出一样的裂缝。
struct Scatter
{
    uint32_t state;
    float next()
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return static_cast<float>(state >> 8) / 16777216.0f;
    }
};

// 熔岩向战场渗透的裂纹。不画不透明的底色（那会在前沿外形成一条和地面脱节的暗带），也不画一根根往外伸的线
// （那像插在地上的树杈）。做法是：
//   1. 先铺两层很淡的软晕——焦黑色和暖橙色，从前沿向外渐隐到 0，外沿高低不齐（有的地方渗得远），没有明确的边；
//   2. 再画一张龟裂的蜂窝网：缝彼此相连、三条缝交于一点，和干裂的泥地一样，只有这样的缝才读作“贴在地面上”；
//   3. 缝从熔岩边长出来，越远越细、越暗、越稀，一条条断开消失；缝与缝之间不填色，直接露出战场地面。
// 蜂窝的做法：横排错开半格的节点（轻微抖动）当作格子中心，每个格子的六个角取“它和相邻两格”三个中心的重心，
// 这样相邻格子共用角，缝严丝合缝；每格只画朝东、东北、西北三条边，每条缝只画一次。
// 水平面在斜俯视下纵向被压短，所以节点的行距只有横向格距的一半左右，越远越密一点。
constexpr float SEEP_CELL = 34.0f;        // 蜂窝格子的横向宽度
constexpr float SEEP_FLATTEN = 0.50f;     // 纵向压短的比例
constexpr float SEEP_REACH = 58.0f;       // 渗透的基础距离（满尺寸带）
constexpr float SEEP_PERSPECTIVE = 0.965f;  // 每远一行，行距再缩短一点
constexpr float SEEP_ANCHOR_ROWS = 4.0f;  // 靠近前沿的几行贴着前沿的起伏，再远就渐渐只留平均高度

// 渗透得有远有近：沿横向平滑变化的 0..1，大部分地方是 0.2~0.5，偶尔有一长段渗得特别远。
float seepVein(float x)
{
    const float a = std::sin(x * 0.0113f + 0.7f) * std::sin(x * 0.0271f + 2.1f);
    return std::clamp(0.35f + 0.75f * a, 0.0f, 1.0f);
}

struct Seam
{
    Vec2 a, b;        // a 离熔岩近，b 离熔岩远
    float ua, ub;     // 两端到熔岩边的归一化距离：0 在边上，1 渗透的尽头
};

Color4F seamColor(float u, float alpha)
{
    const float t = std::clamp(u, 0.0f, 1.0f);
    // 靠近熔岩是亮橙黄，渗远了变成暗红褐——热量散掉、岩浆冷成了地里的暗红缝。
    return Color4F(1.00f - 0.36f * t, 0.60f - 0.42f * t, 0.16f - 0.10f * t, alpha);
}

// 一条缝：两端各有自己的宽度和颜色，画成一个渐变的四边形。
void drawSeamQuad(DrawNode* node, const Seam& seam, float widthA, float widthB, const Color4F& colorA, const Color4F& colorB)
{
    Vec2 direction = seam.b - seam.a;
    const float length = direction.length();
    if (length < 1e-3f) return;
    direction = direction / length;
    const Vec2 normal(-direction.y, direction.x);
    const Vec2 a0 = seam.a + normal * (widthA * 0.5f), a1 = seam.a - normal * (widthA * 0.5f);
    const Vec2 b0 = seam.b + normal * (widthB * 0.5f), b1 = seam.b - normal * (widthB * 0.5f);
    const Vec2 first[3] = {a0, a1, b1};
    const Color4F firstColors[3] = {colorA, colorA, colorB};
    const Vec2 second[3] = {a0, b1, b0};
    const Color4F secondColors[3] = {colorA, colorB, colorB};
    node->drawColoredTriangle(first, firstColors);
    node->drawColoredTriangle(second, secondColors);
}

// 软晕：从前沿向外渐隐的一层颜色，外沿高度随 x 变化（seepVein），所以没有一条平直的边。
void drawSeepHalo(DrawNode* node, float width, float height, float reachBase, const Color4F& nearColor, float reachFactor,
                  float veinGain)
{
    const int steps = std::max(1, static_cast<int>(std::ceil(width / EDGE_STEP)));
    const Color4F farColor(nearColor.r, nearColor.g, nearColor.b, 0.0f);
    for (int step = 0; step < steps; ++step)
    {
        const float xa = width * static_cast<float>(step) / steps;
        const float xb = width * static_cast<float>(step + 1) / steps;
        const float reachA = reachBase * reachFactor * (1.0f + veinGain * seepVein(xa));
        const float reachB = reachBase * reachFactor * (1.0f + veinGain * seepVein(xb));
        const float ya = edgeHeight(xa, height), yb = edgeHeight(xb, height);
        gradientQuad(node, xa, xb, ya - 1.0f, yb - 1.0f, ya + reachA, yb + reachB, nearColor, nearColor, farColor, farColor);
    }
}

void drawSeepage(DrawNode* node, float width, float height)
{
    const float scale = std::clamp(height / 120.0f, 0.55f, 1.0f);
    const float cellWidth = SEEP_CELL * (0.70f + 0.30f * scale);
    const float reachBase = SEEP_REACH * scale;
    constexpr float VEIN_GAIN = 0.80f;
    const float maxReach = reachBase * (1.0f + VEIN_GAIN);
    const float meanLine = height - edgeDip(height) * 0.5f;

    // 软晕：先焦黑再暖橙。颜色取战场夯土的深褐，淡淡一层，让地面“被烤过”但仍是地面。
    drawSeepHalo(node, width, height, reachBase, Color4F(0.11f, 0.065f, 0.045f, 0.34f), 1.25f, VEIN_GAIN);
    drawSeepHalo(node, width, height, reachBase, Color4F(1.00f, 0.42f, 0.10f, 0.22f), 0.62f, VEIN_GAIN);

    // 蜂窝节点。行 i 对应第 i-1 排；第 0 排和最外一排是辅助排（让真正画的格子都有完整的邻居），不画缝。
    const float rowBase = cellWidth * 0.866f * SEEP_FLATTEN;
    const int drawRows = std::max(3, static_cast<int>(std::ceil(maxReach / (rowBase * 0.80f))) + 1);
    const int rows = drawRows + 2;
    const int columns = static_cast<int>(std::ceil(width / cellWidth)) + 4;
    Scatter scatter{0x51ed270bu};
    std::vector<Vec2> nodes(static_cast<size_t>(rows * columns));
    const auto at = [&](int i, int j) -> const Vec2& { return nodes[static_cast<size_t>(i * columns + j)]; };
    float offset = -rowBase;  // 第 0 排（辅助排）在前沿以下
    float rowStep = rowBase;
    for (int i = 0; i < rows; ++i)
    {
        const float anchor = std::max(0.0f, 1.0f - static_cast<float>(i - 1) / SEEP_ANCHOR_ROWS);
        for (int j = 0; j < columns; ++j)
        {
            const float x = (static_cast<float>(j - 1) + 0.5f * static_cast<float>(i & 1)) * cellWidth +
                            (scatter.next() - 0.5f) * cellWidth * 0.78f;
            const float edge = edgeHeight(std::clamp(x, 0.0f, width), height);
            const float line = meanLine + (edge - meanLine) * anchor;
            const float y = line + offset + (scatter.next() - 0.5f) * rowStep * 0.70f;
            nodes[static_cast<size_t>(i * columns + j)] = Vec2(x, y);
        }
        offset += rowStep;
        rowStep *= SEEP_PERSPECTIVE;
    }

    // 邻居（奇数行整体右移半格）。
    const auto east = [&](int i, int j) { return at(i, j + 1); };
    const auto west = [&](int i, int j) { return at(i, j - 1); };
    const auto northEast = [&](int i, int j) { return at(i + 1, (i & 1) ? j + 1 : j); };
    const auto northWest = [&](int i, int j) { return at(i + 1, (i & 1) ? j : j - 1); };
    const auto southEast = [&](int i, int j) { return at(i - 1, (i & 1) ? j + 1 : j); };
    const auto centroid = [](const Vec2& p, const Vec2& q, const Vec2& r) { return (p + q + r) * (1.0f / 3.0f); };

    std::vector<Seam> seams;
    const auto addSeam = [&](const Vec2& p, const Vec2& q, float keepRoll) {
        const Vec2& near = p.y < q.y ? p : q;
        const Vec2& far = p.y < q.y ? q : p;
        const float nearEdge = edgeHeight(std::clamp(near.x, 0.0f, width), height);
        const float farEdge = edgeHeight(std::clamp(far.x, 0.0f, width), height);
        if (far.y < nearEdge - 2.0f) return;  // 整条缝都在熔岩里：画出来也只是橙叠橙，省掉
        const float reach = reachBase * (1.0f + VEIN_GAIN * seepVein(0.5f * (near.x + far.x)));
        const float ua = std::max(0.0f, near.y - nearEdge) / reach;
        const float ub = std::max(0.0f, far.y - farEdge) / reach;
        if (ua >= 1.0f) return;
        const float mid = 0.5f * (ua + ub);
        if (keepRoll > 1.0f - std::pow(std::min(1.0f, mid), 0.85f)) return;  // 越远越稀，一条条断开
        seams.push_back({near, far, std::min(1.0f, ua), std::min(1.0f, ub)});
    };
    for (int i = 1; i <= drawRows; ++i)
        for (int j = 1; j < columns - 2; ++j)
        {
            const Vec2& self = at(i, j);
            const Vec2 vEastNorth = centroid(self, east(i, j), northEast(i, j));
            const Vec2 vNorth = centroid(self, northEast(i, j), northWest(i, j));
            const Vec2 vWestNorth = centroid(self, northWest(i, j), west(i, j));
            const Vec2 vSouthEast = centroid(self, southEast(i, j), east(i, j));
            const float rollEast = scatter.next(), rollNorthEast = scatter.next(), rollNorthWest = scatter.next();
            addSeam(vSouthEast, vEastNorth, rollEast);
            addSeam(vEastNorth, vNorth, rollNorthEast);
            addSeam(vNorth, vWestNorth, rollNorthWest);
        }

    // 先画所有缝的外晕，再画所有缝的亮芯，亮芯不会被相邻缝的外晕盖住。
    for (const auto& seam : seams)
    {
        const float wa = (1.9f - 1.5f * seam.ua) * scale + 0.45f, wb = (1.9f - 1.5f * seam.ub) * scale + 0.45f;
        const float aa = 0.22f * std::pow(1.0f - seam.ua, 1.5f), ab = 0.22f * std::pow(1.0f - seam.ub, 1.5f);
        drawSeamQuad(node, seam, wa * 3.0f, wb * 3.0f, seamColor(seam.ua, aa), seamColor(seam.ub, ab));
    }
    for (const auto& seam : seams)
    {
        const float wa = (1.9f - 1.5f * seam.ua) * scale + 0.45f, wb = (1.9f - 1.5f * seam.ub) * scale + 0.45f;
        const float aa = 0.95f * std::pow(1.0f - seam.ua, 1.3f), ab = 0.95f * std::pow(1.0f - seam.ub, 1.3f);
        drawSeamQuad(node, seam, wa, wb, seamColor(seam.ua, aa), seamColor(seam.ub, ab));
    }
}
}  // namespace

float edgeDip(float bandHeight)
{
    return std::min(EDGE_DIP_MAX, std::max(0.0f, bandHeight) * EDGE_DIP_RATIO);
}

float edgeBulge(float bandHeight)
{
    return std::min(EDGE_BULGE_MAX, std::max(0.0f, bandHeight) * EDGE_BULGE_RATIO);
}

float flowHeight(float bandHeight)
{
    return std::max(0.0f, bandHeight - edgeDip(bandHeight));
}

float edgeHeight(float x, float bandHeight)
{
    const float dip = edgeDip(bandHeight);
    const float bulge = edgeBulge(bandHeight);
    // 三层不同波长的起伏叠在一起：大的凹凸、中等的锯齿、细碎的毛边，合起来落在 [-1, 1]。
    const float wobble = 0.55f * std::sin(x * 0.045f + 0.6f) + 0.30f * std::sin(x * 0.13f + 2.1f) +
                         0.15f * std::sin(x * 0.37f + 4.0f);
    // 偶尔有一条“舌头”向外淌出去：窄而尖，取正弦的六次方，大部分地方为 0。
    const float tongue = std::pow(std::max(0.0f, std::sin(x * 0.021f + 1.3f)), 6.0f) * (0.6f + 0.4f * std::sin(x * 0.09f));
    return bandHeight - dip * 0.5f + dip * 0.5f * wobble + bulge * tongue;
}

void drawBody(DrawNode* node, float width, float height)
{
    if (width <= 0.0f || height <= 0.0f) return;
    const float flowTop = flowHeight(height);
    const float floor = std::min(2.0f, height * 0.05f);

    // 近墙一侧：岩浆被城墙的影子压暗，贴墙脚一条更深的暗边。
    node->drawSolidRect(Vec2(0.0f, 0.0f), Vec2(width, floor), Color4F(0.20f, 0.06f, 0.04f, 1.0f));

    const Color4F edgeLow(0.55f, 0.12f, 0.04f, 1.0f);   // 近墙一侧：被城墙的影子压暗
    const Color4F core(1.00f, 0.58f, 0.14f, 1.0f);      // 中间最亮
    const Color4F edgeHigh(0.66f, 0.15f, 0.05f, 1.0f);  // 远边：往前沿去渐渐冷却发暗
    const Color4F rim(1.00f, 0.56f, 0.14f, 1.0f);       // 前沿上一圈刚涌出来的熔融边
    // 横向的明暗：相邻列之间平滑过渡，让岩浆面不是一整块匀色。
    const float brightness[7] = {0.94f, 1.04f, 0.97f, 1.07f, 0.95f, 1.03f, 0.98f};

    // 岩浆面：从贴墙脚到前沿凹得最深处，分成几列渐变（先暗后亮再暗）。
    if (flowTop > floor)
    {
        const float mid = floor + (flowTop - floor) * 0.50f;
        constexpr int COLUMNS = 18;
        for (int column = 0; column < COLUMNS; ++column)
        {
            const float xa = width * static_cast<float>(column) / COLUMNS;
            const float xb = width * static_cast<float>(column + 1) / COLUMNS;
            const float ba = brightness[column % 7], bb = brightness[(column + 1) % 7];
            gradientQuad(node, xa, xb, floor, floor, mid, mid, shaded(edgeLow, ba), shaded(edgeLow, bb), shaded(core, ba),
                         shaded(core, bb));
            gradientQuad(node, xa, xb, mid, mid, flowTop, flowTop, shaded(core, ba), shaded(core, bb), shaded(edgeHigh, ba),
                         shaded(edgeHigh, bb));
        }
    }

    // 前沿：从凹得最深处到凹凸不齐的边，岩浆越靠边越亮（刚涌出来、还没冷却），边外是一圈暗色的冷却壳。
    const int steps = std::max(1, static_cast<int>(std::ceil(width / EDGE_STEP)));
    const Color4F crustInner(0.13f, 0.05f, 0.04f, 0.75f);
    const Color4F crustOuter(0.13f, 0.05f, 0.04f, 0.0f);
    for (int step = 0; step < steps; ++step)
    {
        const float xa = width * static_cast<float>(step) / steps;
        const float xb = width * static_cast<float>(step + 1) / steps;
        const float ya = edgeHeight(xa, height), yb = edgeHeight(xb, height);
        const float ba = brightness[step % 7], bb = brightness[(step + 1) % 7];
        gradientQuad(node, xa, xb, flowTop, flowTop, ya, yb, shaded(edgeHigh, ba), shaded(edgeHigh, bb), shaded(rim, ba),
                     shaded(rim, bb));
        gradientQuad(node, xa, xb, ya, yb, ya + 5.0f, yb + 5.0f, crustInner, crustInner, crustOuter, crustOuter);
    }
    drawSeepage(node, width, height);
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

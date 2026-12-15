#include "Scene/MoatBankArt.h"

#include "Scene/GradientArt.h"
#include "Scene/GroundTone.h"
#include "Scene/LavaArt.h"

#include <algorithm>
#include <cmath>

using namespace ax;

namespace moat_bank
{
namespace
{
constexpr float STEP = 16.0f;        // 焦土色块的横向分段：外沿的转折点都落在分段边界上
constexpr float BED_DEPTH = 8.0f;    // 河床向带的下沿以下多铺一段，盖住城墙脚下的缝
constexpr float GLOW_REACH = 18.0f;  // 岸线上暖光向外延伸的距离
constexpr uint32_t SEED = 0x51ed270bu;

// 一层焦土：宽度（岸线到外沿的最大距离）、外沿最低的比例、外沿转折点的间距（以分段数计）、泥土色。
// 由外向内共四层，越往里越暗、越窄、越不透明，层层叠起来，是平涂色块一级一级的明暗，不是一整片渐变。
// 前三层的颜色是夯土的褐色（原先地面上那条战线用的颜色，见 battlefield_art::drawTerrain 的 battleLine）逐级加深，过地面色调；
// 最里一层烤成了暗红褐，已经带热。
struct Layer
{
    float width;
    float lowest;
    int minSteps, maxSteps;
    float gapChance;  // 外沿某个转折点塌到几乎贴着岸线的概率：外层因此裂成一块一块的，不是一整条带
    Color4F color;
    bool earth;       // 是泥土色（过地面色调），还是已经烧红了（不过）
};

const Layer LAYERS[] = {
    {50.0f, 0.30f, 3, 5, 0.22f, Color4F(0.34f, 0.28f, 0.21f, 0.46f), true},
    {32.0f, 0.35f, 2, 4, 0.16f, Color4F(0.28f, 0.22f, 0.16f, 0.62f), true},
    {18.0f, 0.45f, 2, 3, 0.00f, Color4F(0.20f, 0.14f, 0.10f, 0.82f), true},
    {7.0f, 0.50f, 1, 2, 0.00f, Color4F(0.27f, 0.11f, 0.06f, 0.92f), false},
};

const Color4F LIP_FRONT(0.16f, 0.085f, 0.065f, 1.0f);  // 冷却岩侧面：深
const Color4F LIP_TOP(0.32f, 0.17f, 0.11f, 1.0f);      // 冷却岩顶面：被熔岩照亮，略亮略暖
const Color4F FISSURE_OUTER(0.52f, 0.14f, 0.05f, 1.0f);
const Color4F FISSURE_CORE(1.00f, 0.56f, 0.13f, 1.0f);

// 窄熔岩的河岸略小一点，但不会小得太多：河岸是背景，不随熔岩宽度成比例缩放。
float sizeFactor(float bandHeight)
{
    return 0.8f + 0.2f * std::clamp(bandHeight / 120.0f, 0.55f, 1.0f);
}

Color4F scaled(const Color4F& color, float brightness)
{
    return Color4F(std::min(1.0f, color.r * brightness), std::min(1.0f, color.g * brightness),
                   std::min(1.0f, color.b * brightness), color.a);
}

// 外沿各分段端点的高度比例：每隔几个分段取一个转折点，相邻转折点之间线性过渡，所以外沿是棱角分明的折线。
std::vector<float> ridge(const Layer& layer, int steps, gradient_art::Scatter& scatter)
{
    const auto pick = [&] {
        return scatter.next() < layer.gapChance ? 0.10f : layer.lowest + (1.0f - layer.lowest) * scatter.next();
    };
    std::vector<float> values(static_cast<size_t>(steps + 1));
    float current = pick();
    values[0] = current;
    int index = 0;
    while (index < steps)
    {
        const int span = layer.minSteps + static_cast<int>(scatter.next() * static_cast<float>(layer.maxSteps - layer.minSteps + 1));
        const int last = std::min(steps, index + std::max(1, span));
        const float target = pick();
        for (int k = index + 1; k <= last; ++k)
            values[static_cast<size_t>(k)] = current + (target - current) * static_cast<float>(k - index) / static_cast<float>(last - index);
        current = target;
        index = last;
    }
    return values;
}

// 竖直两边的梯形：保证是凸的。点的顺序是逆时针。
Piece trapezoid(Piece::Kind kind, float xa, float xb, float lowA, float lowB, float highA, float highB, const Color4F& color)
{
    return {kind, {Vec2(xa, lowA), Vec2(xb, lowB), Vec2(xb, highB), Vec2(xa, highA)}, color};
}

void addBelt(std::vector<Piece>& out, gradient_art::Scatter& scatter, float width, float height, float factor)
{
    const int steps = std::max(1, static_cast<int>(std::ceil(width / STEP)));
    for (const auto& layer : LAYERS)
    {
        Color4F color = layer.color;
        if (layer.earth)
        {
            const float alpha = color.a;
            color = ground_tone::apply(color);
            color.a = alpha;
        }
        const auto top = ridge(layer, steps, scatter);
        for (int s = 0; s < steps; ++s)
        {
            const float xa = width * static_cast<float>(s) / static_cast<float>(steps);
            const float xb = width * static_cast<float>(s + 1) / static_cast<float>(steps);
            const float ya = lava_art::edgeHeight(xa, height), yb = lava_art::edgeHeight(xb, height);
            out.push_back(trapezoid(Piece::Kind::Belt, xa, xb, ya, yb, ya + layer.width * factor * top[static_cast<size_t>(s)],
                                    yb + layer.width * factor * top[static_cast<size_t>(s + 1)], color));
        }
    }
}

// 冷却岩：岸线上一圈岩块，宽窄不一，顶面高低不齐。每块两个面：深色的侧面在下，略亮的顶面在上，棱角分明。
void addLip(std::vector<Piece>& out, gradient_art::Scatter& scatter, float width, float height, float factor)
{
    float x = 0.0f;
    while (x < width - 1.0f)
    {
        const float xb = std::min(width, x + 12.0f + 14.0f * scatter.next());
        const float ea = lava_art::edgeHeight(x, height), eb = lava_art::edgeHeight(xb, height);
        const float hA = (3.5f + 5.0f * scatter.next()) * factor, hB = (3.5f + 5.0f * scatter.next()) * factor;
        const float brightness = 0.85f + 0.35f * scatter.next();
        const float inset = std::min(2.5f, (xb - x) * 0.2f);
        const float midA = ea + hA * 0.62f, midB = eb + hB * 0.62f;
        out.push_back({Piece::Kind::Lip,
                       {Vec2(x, ea - 1.0f), Vec2(xb, eb - 1.0f), Vec2(xb - inset, midB), Vec2(x + inset, midA)},
                       scaled(LIP_FRONT, brightness)});
        out.push_back({Piece::Kind::Lip,
                       {Vec2(x + inset, midA), Vec2(xb - inset, midB), Vec2(xb - inset * 1.6f, eb + hB),
                        Vec2(x + inset * 1.6f, ea + hA)},
                       scaled(LIP_TOP, brightness)});
        x = xb;
    }
}

// 一道裂口：根在岸线上，向外斜着伸出一小段，外层暗红、里层亮橙。根宽接近长度的一半，是岩浆从冷却岩的缝里漫出来的
// 一小撮，不是往地里扎的尖刺（细长的会被看成树杈）。
void addWedge(std::vector<Piece>& out, float root, float rootY, float halfWidth, float lean, float length, float brightness)
{
    out.push_back({Piece::Kind::Fissure,
                   {Vec2(root - halfWidth, rootY), Vec2(root + halfWidth, rootY), Vec2(root + lean, rootY + length)},
                   scaled(FISSURE_OUTER, brightness)});
    out.push_back({Piece::Kind::Fissure,
                   {Vec2(root - halfWidth * 0.5f, rootY), Vec2(root + halfWidth * 0.5f, rootY),
                    Vec2(root + lean * 0.95f, rootY + length * 0.78f)},
                   FISSURE_CORE});
}

void addFissures(std::vector<Piece>& out, gradient_art::Scatter& scatter, float width, float height, float factor)
{
    for (float x = 30.0f + 40.0f * scatter.next(); x < width - 20.0f; x += 45.0f + 55.0f * scatter.next())
    {
        const float rootY = lava_art::edgeHeight(x, height) - 1.0f;
        const float sign = scatter.next() < 0.5f ? -1.0f : 1.0f;
        const float lean = sign * (4.0f + 8.0f * scatter.next()) * factor;
        const float length = (9.0f + 9.0f * scatter.next()) * factor;
        const float halfWidth = (3.6f + 2.4f * scatter.next()) * factor;
        const float brightness = 0.9f + 0.2f * scatter.next();
        const bool branch = scatter.next() < 0.35f;
        const float branchLean = -sign * (3.0f + 5.0f * scatter.next()) * factor;
        addWedge(out, x, rootY, halfWidth, lean, length, brightness);
        if (branch) addWedge(out, x, rootY, halfWidth * 0.8f, branchLean, length * 0.55f, brightness);
    }
}
}  // namespace

float Channel::edgeY(float x) const
{
    return band.origin.y + lava_art::edgeHeight(x - band.origin.x, band.size.height);
}

bool Channel::covers(const Vec2& p, float margin) const
{
    return !empty() && p.y < edgeY(p.x) + margin;
}

std::vector<Piece> pieces(float width, float height)
{
    std::vector<Piece> result;
    if (width <= 0.0f || height <= 0.0f) return result;
    gradient_art::Scatter scatter{SEED};
    const float factor = sizeFactor(height);
    addBelt(result, scatter, width, height, factor);
    addLip(result, scatter, width, height, factor);
    addFissures(result, scatter, width, height, factor);
    return result;
}

void draw(DrawNode* node, const Rect& band)
{
    const float width = band.size.width, height = band.size.height;
    if (width <= 0.0f || height <= 0.0f) return;
    const Vec2 origin = band.origin;
    const int steps = std::max(1, static_cast<int>(std::ceil(width / STEP)));

    // 河床：熔岩带底边与城墙之间留着几个单位的缝，地面在那里是道路或草地的颜色；这里补一层深色河床，
    // 一直铺到岸线（熔岩盖在它上面），不会在城墙脚下透出道路或草地的颜色。
    const Color4F bed(0.20f, 0.06f, 0.04f, 1.0f);
    for (int s = 0; s < steps; ++s)
    {
        const float xa = width * static_cast<float>(s) / static_cast<float>(steps);
        const float xb = width * static_cast<float>(s + 1) / static_cast<float>(steps);
        gradient_art::verticalQuad(node, origin.x + xa, origin.x + xb, origin.y - BED_DEPTH, origin.y - BED_DEPTH,
                                   origin.y + lava_art::edgeHeight(xa, height), origin.y + lava_art::edgeHeight(xb, height),
                                   bed, bed, bed, bed);
    }

    const auto all = pieces(width, height);
    const auto paint = [&](Piece::Kind kind) {
        for (const auto& piece : all)
        {
            if (piece.kind != kind) continue;
            std::vector<Vec2> points = piece.points;
            for (auto& point : points) point += origin;
            node->drawSolidPoly(points.data(), static_cast<unsigned int>(points.size()), piece.color);
        }
    };

    paint(Piece::Kind::Belt);

    // 岸线上的暖光：熔岩把紧挨着它的地面照亮，一层很窄的橙色渐隐，压在焦土之上、冷却岩之下。
    const Color4F glow(1.00f, 0.42f, 0.10f, 0.30f);
    const Color4F glowFar(glow.r, glow.g, glow.b, 0.0f);
    const float reach = GLOW_REACH * sizeFactor(height);
    for (int s = 0; s < steps; ++s)
    {
        const float xa = width * static_cast<float>(s) / static_cast<float>(steps);
        const float xb = width * static_cast<float>(s + 1) / static_cast<float>(steps);
        const float ya = lava_art::edgeHeight(xa, height), yb = lava_art::edgeHeight(xb, height);
        gradient_art::verticalQuad(node, origin.x + xa, origin.x + xb, origin.y + ya, origin.y + yb, origin.y + ya + reach,
                                   origin.y + yb + reach, glow, glow, glowFar, glowFar);
    }

    paint(Piece::Kind::Lip);
    paint(Piece::Kind::Fissure);
}
}  // namespace moat_bank

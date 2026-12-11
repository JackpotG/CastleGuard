#include "Scene/BattlefieldArt.h"

#include "Scene/ArtPen.h"

#include <cmath>
#include <initializer_list>

using namespace ax;

namespace battlefield_art
{
namespace
{
// 烘焙格半宽（设计单位，含抗锯齿的余量）。树的投影偏向右下，范围最大：x 到 1.3r，y 到 -1.4r。
constexpr float TREE_HALF = 48.0f;
constexpr float ROCK_HALF = 14.0f;
constexpr float TUFT_HALF = 14.0f;  // 草丛只向上长，根部在格子中心，上半部分用得到
constexpr float MARGIN = 3.0f;
constexpr float PI = 3.14159265f;

// 荒野装饰的画笔：坐标按“参考尺寸下的像素”书写，按 size / reference 整体缩放，再平移到落点 at。
// 这样每件装饰的原稿只写一遍，登记图集（size = reference）和按实际大小回退绘制走同一份代码。
class WildPen
{
public:
    WildPen(DrawNode* node, const Vec2& at, float size, float reference) : _node(node), _at(at), _k(size / reference) {}

    Vec2 at(float x, float y) const { return _at + Vec2(x, y) * _k; }

    void poly(std::initializer_list<Vec2> points, const Color4F& color) const
    {
        Vec2 mapped[24];
        int count = 0;
        for (const auto& point : points)
            if (count < 24) mapped[count++] = at(point.x, point.y);
        _node->drawSolidPoly(mapped, count, color);
    }
    void line(float x0, float y0, float x1, float y1, const Color4F& color, float width) const
    {
        _node->drawLine(at(x0, y0), at(x1, y1), color, width * _k);
    }
    void circle(float x, float y, float radius, const Color4F& color, int segments = 14) const
    {
        _node->drawSolidCircle(at(x, y), radius * _k, 0.0f, segments, color);
    }
    // 压扁的圆：贴地的影子和焦痕。
    void ellipse(float x, float y, float rx, float ry, const Color4F& color, int segments = 20) const
    {
        _node->drawSolidCircle(at(x, y), rx * _k, 0.0f, segments, 1.0f, ry / rx, color);
    }
    // 星形轮廓（围绕中心 (x, y)，各角半径乘 jitter）铺成三角扇。
    void blob(float x, float y, float rx, float ry, const float* jitter, int count, float scale, const Color4F& color) const
    {
        const Vec2 center = at(x, y);
        Vec2 ring[12];
        for (int i = 0; i < count && i < 12; ++i)
        {
            const float angle = 2.0f * PI * static_cast<float>(i) / static_cast<float>(count);
            ring[i] = center + Vec2(std::cos(angle) * rx * jitter[i], std::sin(angle) * ry * jitter[i]) * (_k * scale);
        }
        for (int i = 0; i < count; ++i) _node->drawTriangle(center, ring[i], ring[(i + 1) % count], color);
    }

private:
    DrawNode* _node;
    Vec2 _at;
    float _k;
};

// 枯树：光秃秃的树干，几根折断的枝杈，根部一个影子。原点在树根。
const Color4F BARK(0.30f, 0.25f, 0.20f, 1.0f);
const Color4F BARK_LIGHT(0.43f, 0.37f, 0.30f, 1.0f);
const Color4F BONE(0.84f, 0.80f, 0.68f, 1.0f);
const Color4F BONE_SHADE(0.66f, 0.62f, 0.52f, 1.0f);
const Color4F SHADOW(0.12f, 0.11f, 0.08f, 0.38f);
const Color4F STONE(0.44f, 0.42f, 0.37f, 1.0f);
const Color4F STONE_LIGHT(0.58f, 0.56f, 0.49f, 1.0f);
const Color4F STONE_SHADE(0.32f, 0.30f, 0.27f, 1.0f);

Rect deadTreeBounds() { return Rect(-25.5f, -5.5f, 49.0f, 72.0f); }
Rect dryTreeBounds() { return Rect(-1.02f * DRY_TREE_REFERENCE, -1.42f * DRY_TREE_REFERENCE, 2.34f * DRY_TREE_REFERENCE, 2.44f * DRY_TREE_REFERENCE); }
Rect boulderBounds() { return Rect(-33.5f, -16.5f, 67.0f, 36.0f); }
Rect bonesBounds() { return Rect(-13.5f, -8.5f, 38.0f, 20.5f); }
Rect scorchBounds() { return Rect(-31.0f, -17.0f, 62.0f, 34.0f); }
Rect dryTuftBounds() { return Rect(-7.5f, -1.5f, 16.0f, 14.5f); }
Rect warBannerBounds() { return Rect(-9.5f, -5.5f, 41.0f, 93.0f); }

// 把一件荒野装饰登记成图集帧：bounds 是图形包围盒（相对名义原点，参考尺寸下），格子以包围盒中心为中心。
using WildArt = void (*)(DrawNode*, const Vec2&, float);
IconSheet::Entry wildEntry(const char* frame, const Rect& bounds, float reference, WildArt art)
{
    const Vec2 center = artCenter(bounds);
    IconSheet::Entry entry;
    entry.frame = frame;
    entry.halfX = bounds.size.width * 0.5f + MARGIN;
    entry.half = bounds.size.height * 0.5f + MARGIN;
    entry.reference = reference;
    entry.pivot = -center;
    entry.page = IconSheet::PAGE_FIELD;
    entry.draw = [art, center, reference](DrawNode* node, const Color4F&) { art(node, -center, reference); };
    return entry;
}
}  // namespace

void drawDeadTree(DrawNode* art, const Vec2& base, float height)
{
    const WildPen pen(art, base, height, DEAD_TREE_REFERENCE);
    pen.ellipse(7.0f, -1.0f, 14.0f, 4.2f, SHADOW);
    pen.poly({{-4.5f, 0.0f}, {5.0f, 0.0f}, {2.4f, 33.0f}, {1.8f, 57.0f}, {-1.8f, 57.0f}, {-2.7f, 33.0f}}, BARK);
    pen.poly({{-4.5f, 0.0f}, {-1.8f, 0.0f}, {-0.6f, 54.0f}, {-1.8f, 57.0f}, {-2.7f, 33.0f}}, BARK_LIGHT);
    pen.line(-2.0f, 30.0f, -18.0f, 48.0f, BARK, 3.0f);
    pen.line(-10.0f, 40.0f, -24.0f, 43.0f, BARK, 1.8f);
    pen.line(2.0f, 36.0f, 16.0f, 56.0f, BARK, 2.7f);
    pen.line(10.0f, 47.0f, 22.0f, 50.0f, BARK, 1.8f);
    pen.line(0.0f, 56.0f, -5.0f, 65.0f, BARK, 1.8f);
    pen.line(0.0f, 56.0f, 4.0f, 63.0f, BARK, 1.8f);
}

// 干树：和旧的绿树同一套造型（影子、深浅三层树冠），换成枯黄偏灰的叶色。
void drawDryTree(DrawNode* art, const Vec2& center, float radius)
{
    const WildPen pen(art, center, radius, DRY_TREE_REFERENCE);
    const float r = DRY_TREE_REFERENCE;
    pen.circle(r * 0.20f, -r * 0.30f, r * 1.1f, Color4F(0.17f, 0.15f, 0.10f, 0.5f), 18);
    pen.circle(0.0f, 0.0f, r, Color4F(0.37f, 0.35f, 0.19f, 1.0f), 20);
    pen.circle(-r * 0.28f, r * 0.19f, r * 0.65f, Color4F(0.47f, 0.44f, 0.24f, 1.0f), 16);
    pen.circle(r * 0.33f, r * 0.26f, r * 0.57f, Color4F(0.55f, 0.51f, 0.28f, 1.0f), 16);
}

// 巨石：一块大岩石带两块碎石，顶面亮、正面中、右侧暗，底下一圈影子。
void drawBoulder(DrawNode* art, const Vec2& center, float radius)
{
    const WildPen pen(art, center, radius, BOULDER_REFERENCE);
    pen.ellipse(4.0f, -11.0f, 30.0f, 5.0f, Color4F(0.12f, 0.12f, 0.09f, 0.45f));
    pen.poly({{-30.0f, -10.0f}, {-28.0f, -2.0f}, {-22.0f, 3.0f}, {-16.0f, -2.0f}, {-17.0f, -10.0f}}, STONE);
    pen.poly({{22.0f, -10.0f}, {24.0f, -3.0f}, {30.0f, 0.0f}, {33.0f, -6.0f}, {31.0f, -10.0f}}, STONE_SHADE);
    pen.poly({{-22.0f, -10.0f}, {-18.0f, 8.0f}, {-4.0f, 18.0f}, {12.0f, 15.0f}, {22.0f, 4.0f}, {20.0f, -10.0f}}, STONE);
    pen.poly({{-18.0f, 8.0f}, {-4.0f, 18.0f}, {12.0f, 15.0f}, {5.0f, 6.0f}, {-9.0f, 4.0f}}, STONE_LIGHT);
    pen.poly({{12.0f, 15.0f}, {22.0f, 4.0f}, {20.0f, -10.0f}, {10.0f, -10.0f}, {14.0f, 2.0f}}, STONE_SHADE);
    pen.line(-14.0f, -2.0f, -2.0f, -5.0f, STONE_SHADE, 1.4f);
}

// 白骨：一个头骨和两根交叉的长骨，随手丢在路边。
void drawBones(DrawNode* art, const Vec2& center, float size)
{
    const WildPen pen(art, center, size, BONES_REFERENCE);
    pen.ellipse(6.0f, -4.0f, 16.0f, 4.0f, Color4F(0.12f, 0.11f, 0.08f, 0.3f));
    pen.line(2.0f, -2.0f, 20.0f, 5.0f, BONE, 3.0f);
    pen.circle(2.0f, -2.0f, 2.1f, BONE, 8);
    pen.circle(20.0f, 5.0f, 2.1f, BONE, 8);
    pen.line(3.0f, 6.0f, 18.0f, -3.0f, BONE_SHADE, 2.6f);
    pen.circle(3.0f, 6.0f, 1.9f, BONE_SHADE, 8);
    pen.circle(18.0f, -3.0f, 1.9f, BONE_SHADE, 8);
    pen.poly({{-10.0f, 0.0f}, {-2.0f, 0.0f}, {-3.0f, -4.0f}, {-9.0f, -4.0f}}, BONE_SHADE);
    pen.circle(-6.0f, 3.0f, 6.0f, BONE, 14);
    pen.circle(-8.0f, 4.0f, 1.4f, Color4F(0.16f, 0.13f, 0.11f, 1.0f), 8);
    pen.circle(-4.0f, 4.0f, 1.4f, Color4F(0.16f, 0.13f, 0.11f, 1.0f), 8);
}

// 焦痕：被火烧过的黑色地面，轮廓不规则，残留几根焦木和一点没熄的火星，是战场上“打过仗”的痕迹。
// 里层的深色偏向一侧，整体半透明，不要画成对称的黑椭圆（那会像一只眼睛）。
void drawScorch(DrawNode* art, const Vec2& center, float size)
{
    const WildPen pen(art, center, size, SCORCH_REFERENCE);
    const float outer[9] = {1.00f, 0.72f, 0.94f, 0.62f, 0.98f, 0.80f, 0.58f, 0.92f, 0.76f};
    pen.blob(0.0f, 0.0f, 30.0f, 15.0f, outer, 9, 1.0f, Color4F(0.13f, 0.10f, 0.08f, 0.45f));
    pen.blob(-7.0f, -1.0f, 30.0f, 15.0f, outer, 9, 0.45f, Color4F(0.08f, 0.06f, 0.05f, 0.5f));
    pen.line(-17.0f, 3.0f, -8.0f, 8.0f, Color4F(0.20f, 0.13f, 0.09f, 1.0f), 2.0f);
    pen.line(9.0f, -4.0f, 20.0f, 1.0f, Color4F(0.20f, 0.13f, 0.09f, 1.0f), 2.0f);
    pen.circle(14.0f, -1.0f, 1.0f, Color4F(0.95f, 0.45f, 0.10f, 0.8f), 8);
}

// 枯草丛：四根干枯发黄的草叶，从根部向上散开。
void drawDryTuft(DrawNode* art, const Vec2& base, float height)
{
    const WildPen pen(art, base, height, DRY_TUFT_REFERENCE);
    const Color4F straw(0.58f, 0.52f, 0.28f, 0.95f);
    pen.line(0.0f, 0.0f, -6.0f, 10.0f, straw, 2.0f);
    pen.line(0.0f, 0.0f, 0.0f, 12.0f, straw, 2.0f);
    pen.line(0.0f, 0.0f, 7.0f, 8.5f, straw, 2.0f);
    pen.line(0.0f, 0.0f, 2.5f, 10.0f, Color4F(0.44f, 0.38f, 0.20f, 0.95f), 2.0f);
}

// 敌军战旗：插在乱石堆里的木杆，杆头一根铁刺，横杆上挂着破烂的暗红旗，旗上一个白色骷髅。
void drawWarBanner(DrawNode* art, const Vec2& base, float height)
{
    const WildPen pen(art, base, height, WAR_BANNER_REFERENCE);
    pen.ellipse(8.0f, -2.0f, 14.0f, 3.5f, SHADOW);
    pen.poly({{-7.0f, -2.0f}, {-4.0f, 3.0f}, {2.0f, 3.0f}, {7.0f, -1.0f}, {5.0f, -4.0f}, {-4.0f, -4.5f}}, STONE_SHADE);
    pen.poly({{-7.0f, -2.0f}, {-4.0f, 3.0f}, {2.0f, 3.0f}, {0.0f, -1.0f}}, STONE);
    pen.poly({{-1.8f, 0.0f}, {1.8f, 0.0f}, {1.5f, 78.0f}, {-1.5f, 78.0f}}, Color4F(0.28f, 0.21f, 0.15f, 1.0f));
    pen.poly({{-2.5f, 78.0f}, {2.5f, 78.0f}, {0.0f, 87.0f}}, Color4F(0.22f, 0.22f, 0.25f, 1.0f));
    pen.line(0.0f, 76.0f, 28.0f, 76.0f, Color4F(0.28f, 0.21f, 0.15f, 1.0f), 2.4f);
    const Color4F cloth(0.45f, 0.10f, 0.09f, 1.0f);
    pen.poly({{1.5f, 75.0f}, {27.0f, 75.0f}, {26.0f, 56.0f}, {22.0f, 60.0f}, {20.0f, 50.0f}, {15.0f, 57.0f},
              {11.0f, 46.0f}, {6.0f, 54.0f}, {1.5f, 48.0f}},
             cloth);
    pen.poly({{15.0f, 75.0f}, {27.0f, 75.0f}, {26.0f, 56.0f}, {22.0f, 60.0f}, {20.0f, 50.0f}, {17.0f, 54.0f}},
             Color4F(0.33f, 0.07f, 0.07f, 1.0f));
    pen.circle(14.0f, 64.0f, 4.5f, BONE, 12);
    pen.poly({{11.5f, 61.5f}, {16.5f, 61.5f}, {16.0f, 58.5f}, {12.0f, 58.5f}}, BONE_SHADE);
    pen.circle(12.5f, 64.8f, 1.1f, Color4F(0.20f, 0.05f, 0.05f, 1.0f), 8);
    pen.circle(15.5f, 64.8f, 1.1f, Color4F(0.20f, 0.05f, 0.05f, 1.0f), 8);
}

std::vector<IconSheet::Entry> sheetEntries()
{
    std::vector<IconSheet::Entry> result;

    IconSheet::Entry tree;
    tree.frame = FRAME_TREE;
    tree.half = TREE_HALF;
    tree.reference = TREE_REFERENCE;
    tree.draw = [](DrawNode* node, const Color4F&) { drawTree(node, Vec2::ZERO, TREE_REFERENCE); };
    result.push_back(std::move(tree));

    IconSheet::Entry rock;
    rock.frame = FRAME_ROCK;
    rock.half = ROCK_HALF;
    rock.reference = ROCK_REFERENCE;
    rock.draw = [](DrawNode* node, const Color4F&) { drawRock(node, Vec2::ZERO, ROCK_REFERENCE); };
    result.push_back(std::move(rock));

    IconSheet::Entry tuft;
    tuft.frame = FRAME_TUFT;
    tuft.half = TUFT_HALF;
    tuft.reference = TUFT_REFERENCE;
    tuft.draw = [](DrawNode* node, const Color4F&) { drawTuft(node, Vec2::ZERO, TUFT_REFERENCE); };
    result.push_back(std::move(tuft));

    // 荒野装饰（战场页）
    result.push_back(wildEntry(FRAME_DEAD_TREE, deadTreeBounds(), DEAD_TREE_REFERENCE, drawDeadTree));
    result.push_back(wildEntry(FRAME_DRY_TREE, dryTreeBounds(), DRY_TREE_REFERENCE, drawDryTree));
    result.push_back(wildEntry(FRAME_BOULDER, boulderBounds(), BOULDER_REFERENCE, drawBoulder));
    result.push_back(wildEntry(FRAME_BONES, bonesBounds(), BONES_REFERENCE, drawBones));
    result.push_back(wildEntry(FRAME_SCORCH, scorchBounds(), SCORCH_REFERENCE, drawScorch));
    result.push_back(wildEntry(FRAME_DRY_TUFT, dryTuftBounds(), DRY_TUFT_REFERENCE, drawDryTuft));
    result.push_back(wildEntry(FRAME_WAR_BANNER, warBannerBounds(), WAR_BANNER_REFERENCE, drawWarBanner));

    return result;
}
}  // namespace battlefield_art

#include "Scene/WallFacilityArt.h"

#include "Scene/ArtPen.h"

#include <cmath>

using namespace ax;

namespace wall_facility_art
{
namespace
{
constexpr float MARGIN = 3.0f;
// 设施显示时多数不放大（缩放不超过 1），按 1.5 倍烘焙已足够清晰，比 2 倍省近一半图集面积。
constexpr float FACILITY_BAKE = 1.5f;

const Color4F IRON(0.22f, 0.23f, 0.26f, 1.0f);
const Color4F IRON_LIGHT(0.36f, 0.37f, 0.41f, 1.0f);
const Color4F WOOD(0.47f, 0.35f, 0.25f, 1.0f);
const Color4F WOOD_DARK(0.33f, 0.24f, 0.17f, 1.0f);
const Color4F BRASS(0.80f, 0.69f, 0.46f, 1.0f);
const Color4F BRONZE(0.67f, 0.54f, 0.32f, 1.0f);

// 魔法塔：符文石柱、金边塔冠和悬浮晶核；加固款多三道青铜箍，晶核光晕更亮。
void drawRuneTower(const ArtPen& pen, bool reinforced)
{
    const auto P = [](float x, float y) { return Vec2(x, y); };
    const Color4F mortar(.29f, .33f, .35f, 1);
    const Color4F stone(.45f, .49f, .51f, 1);
    const Color4F lightStone(.62f, .65f, .64f, 1);
    const Color4F rune(.63f, .85f, .86f, 1);

    pen.poly({P(-35, -4), P(-25, 9), P(29, 9), P(35, -5), P(22, -13), P(-25, -13)}, Color4F(.22f, .26f, .27f, .34f));
    pen.poly({P(-31, -3), P(31, -3), P(31, 5), P(-31, 5)}, mortar);
    pen.poly({P(-31, 5), P(31, 5), P(23, 13), P(-23, 13)}, lightStone);

    pen.poly({P(-22, 8), P(22, 8), P(18, 42), P(-18, 42)}, stone);
    pen.poly({P(13, 8), P(22, 8), P(18, 42), P(10, 42)}, Color4F(.38f, .42f, .44f, 1));
    pen.line(-19, 19, 19, 19, mortar, 1.5f);
    pen.line(-19, 33, 17, 33, mortar, 1.5f);
    pen.poly({P(-8, 25), P(0, 38), P(8, 25), P(0, 15)}, mortar);
    pen.poly({P(-3, 25), P(0, 30), P(3, 25), P(0, 21)}, rune);

    pen.poly({P(-23, 38), P(23, 38), P(26, 47), P(17, 53), P(-17, 53), P(-26, 47)}, lightStone);
    pen.line(-23, 39, 23, 39, mortar, 2);
    pen.line(-23, 46, 23, 46, BRONZE, 2.5f);
    for (const float side : {-1.0f, 1.0f})
    {
        pen.poly({P(side * 9, 51), P(side * 19, 49), P(side * 21, 63), P(side * 15, 61)}, stone);
        pen.line(side * 21, 63, side * 15, 61, BRONZE, 2);
    }
    if (reinforced)
    {
        pen.line(-24, 8, 24, 8, BRONZE, 2.5f);
        pen.line(-18, 11, -15, 37, BRONZE, 2.5f);
        pen.line(18, 11, 15, 37, BRONZE, 2.5f);
    }

    pen.circle(0, RUNE_TOWER_CORE_HEIGHT, 19.0f, Color4F(.49f, .76f, .75f, reinforced ? .29f : .17f), 20);
    const Vec2 crystal[] = {P(0, 85), P(13, 70), P(9, 60), P(0, 54), P(-9, 60), P(-13, 70)};
    pen.poly({crystal[0], crystal[1], crystal[2], crystal[3], crystal[4], crystal[5]}, Color4F(.25f, .50f, .57f, 1));
    pen.poly({crystal[0], P(0, RUNE_TOWER_CORE_HEIGHT), crystal[3], crystal[5]}, Color4F(.47f, .77f, .79f, 1));
    pen.polyLine({crystal[0], crystal[1], crystal[2], crystal[3], crystal[4], crystal[5]}, true, rune, 1.8f);
}

// 弩炮：石台上的木架，两条弩臂拉满弓弦，弩箭指向敌方。
void drawBallista(const ArtPen& pen)
{
    const auto P = [](float x, float y) { return Vec2(x, y); };
    pen.poly({P(-24, -1), P(24, -1), P(18, 8), P(-18, 8)}, Color4F(.45f, .49f, .51f, 1));
    pen.rect(-24, -3, 24, 0, Color4F(.29f, .33f, .35f, 1));
    pen.line(-18, 8, 18, 8, Color4F(.62f, .65f, .64f, 1), 1.6f);
    pen.rect(-3.8f, 6, 3.8f, 42, WOOD);                       // 弩身
    pen.rect(-0.6f, 8, 0.6f, 42, WOOD_DARK);                  // 导槽
    pen.rect(-7, 6, 7, 10, WOOD_DARK);                        // 尾座
    for (const float side : {-1.0f, 1.0f})
    {
        pen.poly({P(side * 4, 30), P(side * 29, 38), P(side * 30, 42), P(side * 5, 35)}, Color4F(.36f, .26f, .18f, 1));  // 弩臂
        pen.line(side * 5, 33, side * 29, 40, WOOD, 2.2f);
        pen.circle(side * 29.5f, 40.5f, 2.2f, IRON_LIGHT, 8);                                                           // 臂端铁件
        pen.line(side * 29.5f, 40.5f, 0, 14, Color4F(.88f, .84f, .70f, 1), 1.2f);                                       // 弓弦
    }
    pen.rect(-5, 25, 5, 28, IRON);                           // 铁箍
    pen.rect(-5, 12, 5, 15, IRON);
    pen.circle(0, 11, 4.4f, BRASS, 12);                      // 绞盘
    pen.line(-4, 11, 4, 11, IRON, 1.4f);
    pen.line(0, 7, 0, 15, IRON, 1.4f);
    pen.line(0, 14, 0, 47, Color4F(.66f, .50f, .30f, 1), 2.0f);                                                          // 弩箭
    pen.poly({P(-3.6f, 46), P(3.6f, 46), P(0, 53)}, IRON_LIGHT);                                                          // 箭镞
}

// 滚油锅：石灶上架一口铁锅，锅里是冒光的热油，灶膛里有火。
void drawCauldron(const ArtPen& pen)
{
    const auto P = [](float x, float y) { return Vec2(x, y); };
    pen.rect(-23, -1, 23, 10, Color4F(.38f, .42f, .44f, 1));
    pen.rect(-23, 9, 23, 11.5f, Color4F(.62f, .65f, .64f, 1));
    for (const float x : {-12.0f, 0.0f, 12.0f})
    {
        pen.poly({P(x - 4.5f, 3), P(x + 4.5f, 3), P(x, 15)}, Color4F(.98f, .52f, .12f, 1));
        pen.poly({P(x - 2.0f, 3), P(x + 2.0f, 3), P(x, 10)}, Color4F(1.0f, .84f, .30f, 1));
    }
    pen.poly({P(-22, 36), P(-17, 17), P(17, 17), P(22, 36), P(25, 40), P(-25, 40)}, IRON);
    pen.poly({P(-19, 36), P(-15, 20), P(-9, 20), P(-12, 36)}, IRON_LIGHT);
    pen.rect(-26, 38, 26, 42, Color4F(.30f, .31f, .35f, 1));
    pen.line(-26, 42, 26, 42, Color4F(.52f, .53f, .58f, 1), 1.4f);
    // 热油：椭圆开口，亮斑表示油面反光
    Vec2 oil[12];
    for (int i = 0; i < 12; ++i)
    {
        const float a = static_cast<float>(i) * 6.2831853f / 12.0f;
        oil[i] = P(22.0f * std::cos(a), 42.0f + 5.5f * std::sin(a));
    }
    pen.poly({oil[0], oil[1], oil[2], oil[3], oil[4], oil[5], oil[6], oil[7], oil[8], oil[9], oil[10], oil[11]},
             Color4F(.13f, .09f, .05f, 1));
    pen.line(-12, 43, -3, 45, Color4F(.78f, .56f, .20f, 1), 1.6f);
    pen.line(6, 40.5f, 13, 42, Color4F(.78f, .56f, .20f, .8f), 1.4f);
    for (const float side : {-1.0f, 1.0f}) pen.circle(side * 27.0f, 36.0f, 2.6f, IRON_LIGHT, 8);  // 提环
}

// 火盆：三条铁腿托着铁盆，盆里是烧红的炭（火焰是独立精灵）。
void drawBrazier(const ArtPen& pen)
{
    const auto P = [](float x, float y) { return Vec2(x, y); };
    pen.line(-9, 15, -14, -1, IRON, 2.6f);
    pen.line(9, 15, 14, -1, IRON, 2.6f);
    pen.line(0, 14, 0, 0, IRON, 2.6f);
    pen.rect(-15, -2, 15, 0.5f, Color4F(.17f, .19f, .20f, .5f));
    pen.poly({P(-17, 26), P(17, 26), P(12, 14), P(-12, 14)}, IRON);
    pen.poly({P(-15, 25), P(-11, 25), P(-8, 16), P(-10, 16)}, IRON_LIGHT);
    pen.line(-17, 26, 17, 26, BRASS, 2.4f);
    pen.line(-12, 19, 12, 19, BRONZE, 1.6f);
    pen.rect(-15, 26, 15, 28.5f, Color4F(.95f, .42f, .10f, 1));
    for (const float x : {-10.0f, -3.0f, 5.0f, 11.0f}) pen.circle(x, 28.5f, 2.4f, Color4F(1.0f, .62f, .16f, 1), 8);
}

// 一簇火焰：三层叠出明暗，底部在原点。
void drawFlame(const ArtPen& pen)
{
    const auto P = [](float x, float y) { return Vec2(x, y); };
    pen.poly({P(0, 32), P(5, 22), P(10, 12), P(8, 4), P(0, 0), P(-8, 4), P(-10, 12), P(-5, 22)}, Color4F(.98f, .50f, .12f, .95f));
    pen.poly({P(0, 24), P(4, 14), P(5, 7), P(0, 2), P(-5, 7), P(-4, 14)}, Color4F(1.0f, .80f, .24f, 1));
    pen.poly({P(0, 14), P(2, 8), P(0, 3), P(-2, 8)}, Color4F(1.0f, .96f, .70f, 1));
}

// 战旗：木杆挑着红底金边的燕尾旗，旗心是金色盾徽。
void drawBanner(const ArtPen& pen)
{
    const auto P = [](float x, float y) { return Vec2(x, y); };
    pen.rect(-7, -1, 7, 5, Color4F(.45f, .49f, .51f, 1));
    pen.rect(-7, 4, 7, 5.6f, Color4F(.62f, .65f, .64f, 1));
    pen.rect(-1.7f, 4, 1.7f, 78, WOOD);
    pen.circle(0, 79, 3.2f, BRASS, 10);
    pen.rect(-18, 69, 18, 72.5f, WOOD_DARK);
    pen.circle(-18, 70.8f, 1.8f, BRASS, 8);
    pen.circle(18, 70.8f, 1.8f, BRASS, 8);
    pen.poly({P(-15, 69), P(15, 69), P(15, 28), P(0, 39), P(-15, 28)}, Color4F(.63f, .17f, .15f, 1));
    pen.poly({P(8, 69), P(15, 69), P(15, 28), P(8, 33)}, Color4F(.50f, .12f, .11f, 1));
    pen.polyLine({P(-15, 69), P(15, 69), P(15, 28), P(0, 39), P(-15, 28)}, true, BRASS, 1.6f);
    pen.poly({P(0, 62), P(7, 54), P(0, 46), P(-7, 54)}, BRASS);
    pen.poly({P(0, 59), P(4, 54), P(0, 49), P(-4, 54)}, Color4F(.63f, .17f, .15f, 1));
}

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

const Spec SPECS[wall_facility::KIND_COUNT] = {
    {nullptr, false, Vec2::ZERO},
    {FRAME_RUNE_TOWER, false, Vec2::ZERO},
    {FRAME_RUNE_TOWER_REINFORCED, false, Vec2::ZERO},
    {FRAME_BALLISTA, false, Vec2::ZERO},
    {FRAME_CAULDRON, false, Vec2::ZERO},
    {FRAME_BRAZIER, true, Vec2(0.0f, 26.0f)},
    {FRAME_BANNER, false, Vec2::ZERO},
};
}  // namespace

const Spec& spec(wall_facility::Kind kind)
{
    return SPECS[static_cast<int>(kind)];
}

void drawFlameShape(DrawNode* node, const Vec2& offset)
{
    drawFlame(ArtPen(node, offset));
}

std::vector<IconSheet::Entry> sheetEntries()
{
    return {
        entry(FRAME_RUNE_TOWER, Rect(-36.5f, -14.5f, 73.0f, 101.0f), FACILITY_BAKE, [](const ArtPen& pen) { drawRuneTower(pen, false); }),
        entry(FRAME_RUNE_TOWER_REINFORCED, Rect(-36.5f, -14.5f, 73.0f, 101.0f), FACILITY_BAKE, [](const ArtPen& pen) { drawRuneTower(pen, true); }),
        entry(FRAME_BALLISTA, Rect(-31.0f, -3.5f, 62.0f, 57.0f), FACILITY_BAKE, drawBallista),
        entry(FRAME_CAULDRON, Rect(-29.0f, -1.5f, 58.0f, 49.0f), FACILITY_BAKE, drawCauldron),
        entry(FRAME_BRAZIER, Rect(-18.0f, -2.5f, 36.0f, 32.0f), FACILITY_BAKE, drawBrazier),
        entry(FRAME_BANNER, Rect(-19.5f, -1.5f, 39.0f, 83.0f), FACILITY_BAKE, drawBanner),
        entry(FRAME_FLAME, Rect(-11.0f, -0.5f, 22.0f, 33.0f), 2.0f, drawFlame),
    };
}
}  // namespace wall_facility_art

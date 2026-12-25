#include "UI/CityBuildingArt.h"

#include "Scene/CityLayout.h"

#include <algorithm>

using namespace ax;

namespace city_building_art
{
namespace
{
struct BuildingSketch
{
    DrawNode* art;
    Rect bounds;

    Vec2 at(float u, float v) const
    {
        return Vec2(bounds.getMinX() + bounds.size.width * u,
                    bounds.getMinY() + bounds.size.height * v);
    }

    void rect(float x0, float y0, float x1, float y1, const Color4F& color) const
    {
        art->drawSolidRect(at(x0, y0), at(x1, y1), color);
    }

    void quad(float ax, float ay, float bx, float by, float cx, float cy,
              float dx, float dy, const Color4F& color) const
    {
        const Vec2 points[] = {at(ax, ay), at(bx, by), at(cx, cy), at(dx, dy)};
        art->drawSolidPoly(points, 4, color);
    }

    void line(float x0, float y0, float x1, float y1, const Color4F& color,
              float width = 2.0f) const
    {
        art->drawLine(at(x0, y0), at(x1, y1), color, width);
    }
};

Color4F darken(const Color4F& color, float amount)
{
    return Color4F(color.r * amount, color.g * amount, color.b * amount, color.a);
}

void drawBuildingShell(const BuildingSketch& b, const Color4F& wall, const Color4F& roof,
                       float wallTop, float roofBack, float roofWidthScale = 1.0f)
{
    b.quad(0.10f, -0.04f, 1.04f, -0.04f, 0.98f, 0.13f, 0.15f, 0.13f,
           Color4F(0.17f, 0.27f, 0.23f, 0.38f));

    // 屋面纵深比正面墙高，形成向下看的视角；墙体也向画面上方收分。
    b.quad(0.05f, 0.02f, 0.95f, 0.02f, 0.89f, wallTop, 0.11f, wallTop, wall);
    b.quad(0.05f, 0.02f, 0.95f, 0.02f, 0.94f, 0.10f, 0.06f, 0.10f,
           darken(wall, 0.72f));
    b.quad(0.05f, 0.02f, 0.12f, 0.02f, 0.18f, wallTop, 0.11f, wallTop,
           darken(wall, 0.81f));
    b.quad(0.88f, 0.02f, 0.95f, 0.02f, 0.89f, wallTop, 0.82f, wallTop,
           darken(wall, 0.81f));
    // 整体轮廓保持梯形，屋脊两端将其分成前后坡与左右侧面。
    const auto roofX = [roofWidthScale](float x) {
        return 0.5f + (x - 0.5f) * roofWidthScale;
    };
    const float frontLeft = roofX(-0.04f);
    const float frontRight = roofX(1.04f);
    const float ridgeLeft = roofX(0.14f);
    const float ridgeRight = roofX(0.86f);
    const float backLeft = roofX(0.04f);
    const float backRight = roofX(0.96f);
    const float ridge = wallTop + (roofBack - wallTop) * 0.68f;
    const Color4F backSlope(roof.r * 1.10f, roof.g * 1.10f, roof.b * 1.10f, roof.a);
    b.quad(frontLeft, wallTop, frontRight, wallTop, backRight, roofBack, backLeft, roofBack,
           darken(roof, 0.78f));
    b.art->drawSolidTriangle(b.at(backRight, roofBack), b.at(frontRight, wallTop),
                             b.at(ridgeRight, ridge), darken(roof, 0.84f),
                             darken(roof, 0.84f));
    b.quad(ridgeLeft, ridge, ridgeRight, ridge, backRight, roofBack, backLeft, roofBack,
           backSlope);
    b.quad(frontLeft, wallTop, frontRight, wallTop, ridgeRight, ridge, ridgeLeft, ridge,
           roof);
    b.line(frontLeft, wallTop, frontRight, wallTop, darken(roof, 0.56f), 3.0f);
    b.line(ridgeLeft, ridge, ridgeRight, ridge, darken(roof, 0.75f), 1.5f);
    b.line(backLeft, roofBack, ridgeLeft, ridge, darken(roof, 0.72f), 1.0f);
    b.line(ridgeLeft, ridge, frontLeft, wallTop, darken(roof, 0.72f), 1.0f);
    b.line(backRight, roofBack, ridgeRight, ridge, darken(roof, 0.72f), 1.0f);
    b.line(ridgeRight, ridge, frontRight, wallTop, darken(roof, 0.72f), 1.0f);
}

void drawArmory(DrawNode* art, const Rect& bounds)
{
    const BuildingSketch b{art, bounds};
    const Color4F iron(0.20f, 0.25f, 0.25f, 1.0f);
    const Color4F brass(0.78f, 0.65f, 0.40f, 1.0f);
    drawBuildingShell(b, Color4F(0.61f, 0.54f, 0.46f, 1.0f),
                      Color4F(0.56f, 0.25f, 0.20f, 1.0f), 0.38f, 0.90f, 0.92f);

    b.quad(0.16f, 0.80f, 0.34f, 0.80f, 0.30f, 0.88f, 0.20f, 0.88f,
           Color4F(0.30f, 0.21f, 0.19f, 1.0f));
    b.quad(0.20f, 0.83f, 0.29f, 0.83f, 0.28f, 1.01f, 0.21f, 1.01f,
           Color4F(0.45f, 0.37f, 0.31f, 1.0f));
    b.quad(0.20f, 0.83f, 0.23f, 0.83f, 0.24f, 1.01f, 0.21f, 1.01f,
           Color4F(0.36f, 0.29f, 0.25f, 1.0f));
    b.rect(0.18f, 0.99f, 0.31f, 1.04f, iron);

    b.quad(0.37f, 0.08f, 0.63f, 0.08f, 0.60f, 0.35f, 0.40f, 0.35f, iron);
    b.quad(0.41f, 0.08f, 0.59f, 0.08f, 0.57f, 0.31f, 0.43f, 0.31f,
           Color4F(0.52f, 0.27f, 0.16f, 1.0f));
    b.line(0.50f, 0.08f, 0.50f, 0.31f, brass);
    b.rect(0.43f, 0.15f, 0.47f, 0.18f, brass);
    b.rect(0.53f, 0.15f, 0.57f, 0.18f, brass);
    b.line(0.19f, 0.10f, 0.19f, 0.32f, iron, 3.0f);
    b.line(0.25f, 0.10f, 0.25f, 0.32f, iron, 3.0f);
    b.line(0.15f, 0.15f, 0.29f, 0.15f, brass, 3.0f);
    for (float x : {0.19f, 0.25f})
        art->drawSolidTriangle(b.at(x, 0.36f), b.at(x - 0.035f, 0.30f),
                               b.at(x + 0.035f, 0.30f), iron, iron);
    art->drawSolidCircle(b.at(0.79f, 0.24f), bounds.size.width * 0.07f,
                         0.0f, 14, iron);
    b.line(0.74f, 0.24f, 0.84f, 0.24f, brass);
    b.line(0.79f, 0.18f, 0.79f, 0.30f, brass);
}

void drawAcademy(DrawNode* art, const Rect& bounds)
{
    const BuildingSketch b{art, bounds};
    const Color4F glass(0.26f, 0.57f, 0.66f, 1.0f);
    const Color4F frame(0.73f, 0.66f, 0.44f, 1.0f);
    drawBuildingShell(b, Color4F(0.76f, 0.76f, 0.69f, 1.0f),
                      Color4F(0.20f, 0.43f, 0.49f, 1.0f), 0.38f, 0.87f);

    b.quad(0.33f, 0.76f, 0.67f, 0.76f, 0.62f, 0.84f, 0.38f, 0.84f,
           Color4F(0.15f, 0.34f, 0.39f, 1.0f));
    art->drawSolidCircle(b.at(0.50f, 1.01f), bounds.size.width * 0.12f,
                         0.0f, 24, glass);
    b.quad(0.39f, 0.79f, 0.61f, 0.79f, 0.60f, 1.02f, 0.40f, 1.02f,
           Color4F(0.60f, 0.67f, 0.65f, 1.0f));
    b.quad(0.39f, 0.79f, 0.43f, 0.79f, 0.44f, 1.02f, 0.40f, 1.02f,
           Color4F(0.48f, 0.56f, 0.56f, 1.0f));
    b.line(0.38f, 1.02f, 0.62f, 1.02f, frame, 3.0f);

    for (float x : {0.24f, 0.76f})
    {
        b.quad(x - 0.07f, 0.12f, x + 0.07f, 0.12f,
               x + 0.05f, 0.33f, x - 0.05f, 0.33f, glass);
        b.line(x, 0.12f, x, 0.33f, frame);
        b.line(x - 0.07f, 0.22f, x + 0.07f, 0.22f, frame);
    }
    b.quad(0.43f, 0.07f, 0.57f, 0.07f, 0.55f, 0.33f, 0.45f, 0.33f,
           Color4F(0.27f, 0.39f, 0.44f, 1.0f));
    b.line(0.50f, 1.02f, 0.50f, 1.16f, frame, 2.0f);
    b.line(0.43f, 1.09f, 0.57f, 1.09f, frame, 2.0f);
    art->drawSolidCircle(b.at(0.50f, 1.09f), bounds.size.width * 0.035f,
                         0.0f, 12, frame);
}

void drawWallworks(DrawNode* art, const Rect& bounds)
{
    const BuildingSketch b{art, bounds};
    const Color4F stone(0.48f, 0.51f, 0.47f, 1.0f);
    const Color4F darkStone(0.30f, 0.35f, 0.34f, 1.0f);
    drawBuildingShell(b, Color4F(0.68f, 0.65f, 0.56f, 1.0f),
                      Color4F(0.40f, 0.43f, 0.31f, 1.0f), 0.38f, 0.87f);

    b.quad(0.55f, 0.76f, 0.82f, 0.76f, 0.79f, 0.84f, 0.60f, 0.84f,
           darkStone);
    b.quad(0.60f, 0.79f, 0.79f, 0.79f, 0.77f, 1.06f, 0.62f, 1.06f, stone);
    b.quad(0.60f, 0.79f, 0.64f, 0.79f, 0.66f, 1.06f, 0.62f, 1.06f,
           darkStone);
    for (float x : {0.60f, 0.67f, 0.74f})
        b.rect(x, 1.04f, x + 0.05f, 1.13f, darkStone);
    b.line(0.70f, 0.83f, 0.70f, 1.02f, darkStone, 2.0f);

    for (float x : {0.07f, 0.82f})
    {
        b.quad(x, 0.10f, x + 0.11f, 0.10f,
               x + 0.10f, 0.37f, x + 0.03f, 0.37f, stone);
        b.rect(x - 0.02f, 0.35f, x + 0.13f, 0.40f, darkStone);
    }
    b.quad(0.33f, 0.09f, 0.67f, 0.09f, 0.63f, 0.33f, 0.37f, 0.33f,
           Color4F(0.31f, 0.28f, 0.23f, 1.0f));
    b.line(0.50f, 0.09f, 0.50f, 0.33f, stone, 2.0f);
    b.line(0.35f, 0.19f, 0.65f, 0.19f, darkStone, 3.0f);
    art->drawSolidCircle(b.at(0.50f, 0.32f), bounds.size.width * 0.06f,
                         0.0f, 14, darkStone);
    b.line(0.46f, 0.32f, 0.54f, 0.32f, Color4F(0.75f, 0.69f, 0.47f, 1.0f));
}

void drawCottage(DrawNode* art, const Rect& bounds)
{
    const BuildingSketch b{art, bounds};
    drawBuildingShell(b, Color4F(0.72f, 0.69f, 0.59f, 1.0f),
                      Color4F(0.42f, 0.46f, 0.34f, 1.0f), 0.41f, 0.96f);
    b.quad(0.65f, 0.82f, 0.82f, 0.82f, 0.79f, 0.89f, 0.68f, 0.89f,
           Color4F(0.29f, 0.34f, 0.27f, 1.0f));
    b.quad(0.69f, 0.85f, 0.78f, 0.85f, 0.77f, 1.05f, 0.70f, 1.05f,
           Color4F(0.48f, 0.43f, 0.37f, 1.0f));
    b.quad(0.22f, 0.12f, 0.36f, 0.12f, 0.34f, 0.36f, 0.24f, 0.36f,
           Color4F(0.31f, 0.52f, 0.57f, 1.0f));
    b.quad(0.61f, 0.08f, 0.77f, 0.08f, 0.75f, 0.35f, 0.63f, 0.35f,
           Color4F(0.36f, 0.30f, 0.25f, 1.0f));
    b.line(0.13f, 0.10f, 0.13f, 0.38f, Color4F(0.48f, 0.37f, 0.26f, 1.0f));
    b.line(0.87f, 0.10f, 0.87f, 0.38f, Color4F(0.48f, 0.37f, 0.26f, 1.0f));
}

void drawTownShop(DrawNode* art, const Rect& bounds)
{
    const BuildingSketch b{art, bounds};
    drawBuildingShell(b, Color4F(0.70f, 0.72f, 0.67f, 1.0f),
                      Color4F(0.42f, 0.36f, 0.32f, 1.0f), 0.45f, 0.95f);
    b.rect(0.17f, 0.25f, 0.83f, 0.29f, Color4F(0.28f, 0.44f, 0.47f, 1.0f));
    b.quad(0.14f, 0.22f, 0.86f, 0.22f, 0.83f, 0.26f, 0.17f, 0.26f,
           Color4F(0.68f, 0.32f, 0.27f, 1.0f));
    b.quad(0.25f, 0.29f, 0.38f, 0.29f, 0.37f, 0.42f, 0.26f, 0.42f,
           Color4F(0.31f, 0.53f, 0.57f, 1.0f));
    b.quad(0.62f, 0.29f, 0.75f, 0.29f, 0.74f, 0.42f, 0.63f, 0.42f,
           Color4F(0.31f, 0.53f, 0.57f, 1.0f));
    b.quad(0.24f, 0.11f, 0.43f, 0.11f, 0.41f, 0.22f, 0.26f, 0.22f,
           Color4F(0.23f, 0.39f, 0.41f, 1.0f));
    b.quad(0.56f, 0.08f, 0.74f, 0.08f, 0.72f, 0.22f, 0.58f, 0.22f,
           Color4F(0.42f, 0.31f, 0.25f, 1.0f));
}
void drawWorkshop(DrawNode* art, const Rect& bounds)
{
    const BuildingSketch b{art, bounds};
    const Color4F brass(.76f, .65f, .39f, 1), iron(.22f, .28f, .28f, 1);
    const Color4F glass(.36f, .67f, .69f, 1), timber(.33f, .28f, .22f, 1);
    drawBuildingShell(b, Color4F(.70f, .64f, .51f, 1), Color4F(.31f, .40f, .36f, 1), .38f, .90f, .92f);

    // 左侧锻炉烟囱、中央采光阁楼、右侧盾旗，共同表达工坊的三类研修。
    b.quad(.14f, .78f, .30f, .78f, .28f, 1.05f, .16f, 1.05f, Color4F(.46f, .42f, .34f, 1));
    b.rect(.12f, 1.02f, .32f, 1.08f, iron);
    b.line(.15f, .89f, .29f, .89f, brass, 1);
    b.quad(.36f, .61f, .67f, .61f, .65f, .85f, .39f, .85f, Color4F(.65f, .62f, .49f, 1));
    art->drawSolidTriangle(b.at(.33f, .83f), b.at(.70f, .83f), b.at(.51f, 1.03f), iron, iron);
    b.line(.33f, .83f, .51f, 1.03f, brass, 2);
    b.line(.51f, 1.03f, .70f, .83f, brass, 2);
    const Vec2 crystal[] = {b.at(.51f, .78f), b.at(.57f, .71f), b.at(.51f, .64f), b.at(.45f, .71f)};
    art->drawSolidPoly(crystal, 4, glass);
    b.line(.51f, .66f, .51f, .76f, Color4F(.74f, .91f, .82f, 1), 1);

    b.quad(.38f, .07f, .62f, .07f, .60f, .34f, .40f, .34f, timber);
    b.quad(.41f, .08f, .59f, .08f, .58f, .30f, .42f, .30f, Color4F(.58f, .34f, .18f, 1));
    b.line(.50f, .08f, .50f, .30f, brass, 1.5f);
    for (float x : {.22f, .78f})
    {
        b.quad(x - .055f, .15f, x + .055f, .15f, x + .045f, .31f, x - .045f, .31f, glass);
        b.line(x, .15f, x, .31f, brass, 1);
    }
    // 门前铁砧让建筑仍有明确的锻造设施辨识度。
    b.rect(.02f, .07f, .22f, .11f, timber);
    b.quad(.06f, .11f, .18f, .11f, .16f, .20f, .09f, .20f, iron);
    b.quad(.03f, .20f, .22f, .20f, .25f, .25f, .01f, .25f, iron);
    b.line(.02f, .25f, .24f, .25f, brass, 1.5f);
}

// 低矮两翼与城堡工坊共用斜投影和材质。钟室、拱口和分面屋顶向上收分。
void drawOathTower(DrawNode* art, const Rect& bounds)
{
    const BuildingSketch b{art, bounds};
    const Color4F stone(.71f,.65f,.52f,1), trim(.84f,.74f,.54f,1), iron(.20f,.27f,.26f,1);
    const Color4F tile(.29f,.41f,.38f,1), shade(.19f,.27f,.26f,1), wood(.36f,.28f,.21f,1);
    const Color4F brass(.80f,.60f,.28f,1), gilt(.97f,.79f,.41f,1), glass(.39f,.69f,.67f,1);
    drawBuildingShell(b, stone, tile, .28f, .56f, .88f);
    for (float x : {.185f,.815f})
    {
        b.rect(x-.043f,.12f,x+.043f,.24f,iron);
        b.rect(x-.032f,.13f,x+.032f,.23f,glass);
        b.line(x,.13f,x,.23f,trim,1.8f);
    }
    b.quad(.27f,.03f,.73f,.03f,.68f,.80f,.32f,.80f,stone);
    b.quad(.62f,.03f,.73f,.03f,.68f,.80f,.60f,.80f,darken(stone,.77f));
    b.quad(.27f,.03f,.33f,.03f,.37f,.80f,.32f,.80f,trim);
    b.rect(.26f,.02f,.74f,.09f,wood);
    b.rect(.24f,.02f,.76f,.055f,darken(stone,.74f));
    b.rect(.38f,.085f,.62f,.285f,wood);
    b.rect(.405f,.085f,.595f,.267f,Color4F(.59f,.36f,.21f,1));
    b.line(.5f,.09f,.5f,.26f,brass);
    b.rect(.265f,.31f,.735f,.37f,shade);
    b.line(.26f,.375f,.74f,.375f,trim,3);
    for (float x : {.32f,.68f}) b.rect(x-.019f,.114f,x+.019f,.285f,trim);
    // 暗拱里用亮面勾出铜钟的钟肩、钟腰、钟唇与钟舌。
    art->drawSolidCircle(b.at(.50f,.607f),bounds.size.width*.136f,0,32,iron);
    b.rect(.364f,.4f,.636f,.608f,iron);
    b.line(.50f,.73f,.50f,.66f,brass,3);
    art->drawSolidCircle(b.at(.5f,.437f),bounds.size.width*.024f,0,14,gilt);
    art->drawSolidCircle(b.at(.5f,.596f),bounds.size.width*.077f,0,24,brass);
    b.quad(.396f,.485f,.604f,.485f,.576f,.606f,.424f,.606f,brass);
    b.quad(.418f,.49f,.463f,.49f,.469f,.64f,.445f,.617f,gilt);
    b.rect(.382f,.466f,.618f,.495f,gilt);
    b.line(.41f,.517f,.59f,.517f,wood,1.6f);
    b.rect(.234f,.752f,.766f,.793f,shade);
    b.quad(.217f,.79f,.783f,.79f,.55f,1.064f,.45f,1.064f,tile);
    b.quad(.58f,.79f,.783f,.79f,.55f,1.064f,.516f,1.064f,shade);
    b.quad(.217f,.79f,.35f,.79f,.49f,1.064f,.45f,1.064f,Color4F(.39f,.51f,.45f,1));
    b.line(.216f,.792f,.784f,.792f,brass,2.5f);
    b.line(.5f,1.043f,.5f,1.14f,wood,3);
    b.quad(.505f,1.135f,.67f,1.115f,.627f,1.067f,.505f,1.079f,Color4F(.60f,.25f,.19f,1));
    b.quad(.5f,.825f,.55f,.89f,.5f,.958f,.45f,.89f,brass);
    b.quad(.5f,.845f,.535f,.89f,.5f,.938f,.465f,.89f,glass);
}

void drawWorkshopSignLayer(DrawNode* art, const Rect& bounds)
{
    const BuildingSketch b{art, bounds};
    const Color4F brass(.76f, .65f, .39f, 1), iron(.22f, .28f, .28f, 1);
    b.line(.89f, .15f, .89f, .67f, iron, 2);
    const Vec2 shield[] = {b.at(.80f, .62f), b.at(.98f, .62f), b.at(.97f, .43f), b.at(.89f, .36f), b.at(.81f, .43f)};
    art->drawSolidPoly(shield, 5, Color4F(.32f, .43f, .35f, 1));
    art->drawPoly(shield, 5, true, brass, 1.5f);
    b.line(.89f, .43f, .89f, .57f, brass, 1.5f);
    b.line(.84f, .51f, .94f, .51f, brass, 1.5f);
}

// ---- 图集登记 ----

// 设计分辨率：占地尺寸以它为准（与 CastleWorldLayout 的 720×1280 同源）。
constexpr float DESIGN_WIDTH = 720.0f;
constexpr float DESIGN_HEIGHT = 1280.0f;
constexpr float MARGIN = 3.0f;  // 烘焙格在包围盒外多留的抗锯齿余量

// 图形在占地矩形坐标里的包围盒，用 u、v 比例表示（可以超出 0 到 1：屋檐、烟囱、阴影都伸出占地）。
struct Extent
{
    float u0, v0, u1, v1;
};

// 登记一帧：格子以包围盒的中心为中心；显示时节点原点是占地矩形的左下角（pivot = 左下角相对格子中心的位置）。
IconSheet::Entry makeEntry(const char* frame, const Size& reference, const Extent& extent,
                           void (*art)(DrawNode*, const Rect&))
{
    const Vec2 low(extent.u0 * reference.width, extent.v0 * reference.height);
    const Vec2 high(extent.u1 * reference.width, extent.v1 * reference.height);
    const Vec2 center = (low + high) * 0.5f;
    IconSheet::Entry entry;
    entry.frame = frame;
    entry.halfX = (high.x - low.x) * 0.5f + MARGIN;
    entry.half = (high.y - low.y) * 0.5f + MARGIN;
    entry.pivot = -center;
    entry.page = entry.frame == FRAME_OATH_TOWER ? IconSheet::PAGE_OATH : IconSheet::PAGE_CITY;
    entry.draw = [art, reference, center](DrawNode* node, const Color4F&) {
        art(node, Rect(-center, reference));  // 占地左下角落在 -center，包围盒中心落在原点
    };
    return entry;
}
}  // namespace

void draw(DrawNode* art, Kind kind, const Rect& bounds)
{
    switch (kind)
    {
    case Kind::Armory: drawArmory(art, bounds); break;
    case Kind::Academy: drawAcademy(art, bounds); break;
    case Kind::Wallworks: drawWallworks(art, bounds); break;
    case Kind::Cottage: drawCottage(art, bounds); break;
    case Kind::TownShop: drawTownShop(art, bounds); break;
    case Kind::OathTower: drawOathTower(art, bounds); break;
    case Kind::Workshop: drawWorkshop(art, bounds); break;
    }
}

void drawWorkshopSign(DrawNode* art, const Rect& bounds)
{
    drawWorkshopSignLayer(art, bounds);
}

const char* frameOf(Kind kind)
{
    switch (kind)
    {
    case Kind::Armory: return FRAME_ARMORY;
    case Kind::Academy: return FRAME_ACADEMY;
    case Kind::Wallworks: return FRAME_WALLWORKS;
    case Kind::OathTower: return FRAME_OATH_TOWER;
    case Kind::Workshop: return FRAME_WORKSHOP;
    case Kind::Cottage: return FRAME_COTTAGE;
    case Kind::TownShop: return FRAME_TOWN_SHOP;
    default: return nullptr;
    }
}

const char* signFrameOf(Kind kind)
{
    return kind == Kind::Workshop ? FRAME_WORKSHOP_SIGN : nullptr;
}

Size referenceSize(Kind kind)
{
    const Size design(DESIGN_WIDTH, DESIGN_HEIGHT);
    if (kind == Kind::Cottage || kind == Kind::TownShop) return city_layout::houseSize(design);
    return city_layout::workshopSize(design);
}

std::vector<IconSheet::Entry> sheetEntries()
{
    return {
        makeEntry(FRAME_OATH_TOWER, referenceSize(Kind::OathTower), {-.04f, -.06f, 1.06f, 1.16f}, drawOathTower),
        makeEntry(FRAME_ARMORY, referenceSize(Kind::Armory), {-0.06f, -0.06f, 1.06f, 1.08f}, drawArmory),
        makeEntry(FRAME_ACADEMY, referenceSize(Kind::Academy), {-0.06f, -0.06f, 1.06f, 1.20f}, drawAcademy),
        makeEntry(FRAME_WALLWORKS, referenceSize(Kind::Wallworks), {-0.06f, -0.06f, 1.06f, 1.17f}, drawWallworks),
        makeEntry(FRAME_WORKSHOP, referenceSize(Kind::Workshop), {-0.03f, -0.06f, 1.03f, 1.10f}, drawWorkshop),
        makeEntry(FRAME_WORKSHOP_SIGN, referenceSize(Kind::Workshop), {0.76f, 0.12f, 1.01f, 0.70f},
                  drawWorkshopSignLayer),
        makeEntry(FRAME_COTTAGE, referenceSize(Kind::Cottage), {-0.06f, -0.06f, 1.06f, 1.08f}, drawCottage),
        makeEntry(FRAME_TOWN_SHOP, referenceSize(Kind::TownShop), {-0.06f, -0.06f, 1.06f, 1.02f}, drawTownShop),
    };
}
}  // namespace city_building_art

#include "UI/CityBuildingView.h"

#include <algorithm>

using namespace ax;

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

void drawWorkshopSign(DrawNode* art, const Rect& bounds)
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
}  // namespace

CityBuildingView* CityBuildingView::create(Kind kind)
{
    auto* view = new CityBuildingView();
    if (view->initWithKind(kind))
    {
        view->autorelease();
        return view;
    }
    AX_SAFE_DELETE(view);
    return nullptr;
}

bool CityBuildingView::initWithKind(Kind kind)
{
    if (!Node::init()) return false;
    _kind = kind;
    _art = DrawNode::create();
    addChild(_art);
    if (kind == Kind::Workshop)
    {
        // DrawNode 会把细线排在填色后绘制；盾旗独立成层，才能遮住屋顶细线。
        _foregroundArt = DrawNode::create();
        addChild(_foregroundArt, 1);
    }
    const char* name = "";
    const char* detail = "";
    switch (kind)
    {
    case Kind::Armory: name = "军械所"; detail = "弓箭强化"; break;
    case Kind::Academy: name = "研究院"; detail = "技能科技"; break;
    case Kind::Wallworks: name = "城防营"; detail = "城墙加固"; break;
    case Kind::Workshop: name = "城堡工坊"; detail = "属性 · 法术 · 城防"; break;
    case Kind::Cottage:
    case Kind::TownShop: break;
    }
    _title = ui::Text::create(name, "Arial", 26);
    _title->setTextColor(Color4B(20, 44, 43, 255));
    _detail = ui::Text::create(detail, "Arial", 18);
    _detail->setTextColor(Color4B(43, 69, 62, 255));
    addChild(_title, 1);
    addChild(_detail, 1);
    return true;
}

void CityBuildingView::layout(const Rect& bounds)
{
    setPosition(bounds.origin);
    setContentSize(bounds.size);
    _art->clear();
    if (_foregroundArt) _foregroundArt->clear();
    const Rect local(Vec2::ZERO, bounds.size);
    switch (_kind)
    {
    case Kind::Armory: drawArmory(_art, local); break;
    case Kind::Academy: drawAcademy(_art, local); break;
    case Kind::Wallworks: drawWallworks(_art, local); break;
    case Kind::Cottage: drawCottage(_art, local); break;
    case Kind::TownShop: drawTownShop(_art, local); break;
    case Kind::Workshop:
        drawWorkshop(_art, local);
        drawWorkshopSign(_foregroundArt, local);
        break;
    }
    _title->setFontSize(std::min(26.0f, bounds.size.width / 4.4f));
    _detail->setFontSize(std::min(18.0f, bounds.size.width / 4.5f));
    _title->setPosition(Vec2(bounds.size.width * .5f, -20));
    _detail->setPosition(Vec2(bounds.size.width * .5f, -43));
}

bool CityBuildingView::containsWorldPoint(const Vec2& point) const
{
    if (!isVisible()) return false;
    const auto size = getContentSize();
    return Rect(-12, -54, size.width + 24, size.height * 1.20f + 68).containsPoint(convertToNodeSpace(point));
}

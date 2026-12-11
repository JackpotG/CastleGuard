#include "UI/IconArt.h"

#include <cmath>

using namespace ax;

namespace IconArt
{
namespace
{
const Color4F GOLD(0.96f, 0.72f, 0.22f, 1.0f);
const Color4F CRYSTAL(0.39f, 0.82f, 0.94f, 1.0f);

void coin(DrawNode* art, float x)
{
    art->drawSolidCircle(Vec2(x, 0.0f), 22.0f, 0.0f, 24, GOLD);
    art->drawCircle(Vec2(x, 0.0f), 16.0f, 0.0f, 24, false, Color4F(1.0f, 0.90f, 0.46f, 1.0f), 3.0f);
}

void gem(DrawNode* art, float x)
{
    const Vec2 points[] = {Vec2(x, 25.0f), Vec2(x + 20.0f, 4.0f), Vec2(x + 12.0f, -20.0f),
                           Vec2(x - 12.0f, -20.0f), Vec2(x - 20.0f, 4.0f)};
    art->drawSolidPoly(points, 5, CRYSTAL);
    art->drawLine(points[0], points[2], Color4F(0.80f, 0.97f, 1.0f, 1.0f), 2.0f);
}
}  // namespace

void drawChoiceCoins(DrawNode* art) { coin(art, 0.0f); }

void drawChoiceCrystals(DrawNode* art) { gem(art, 0.0f); }

void drawChoiceSupplies(DrawNode* art)
{
    coin(art, -14.0f);
    gem(art, 17.0f);
}

void drawChoiceWallKit(DrawNode* art)
{
    const Vec2 shield[] = {Vec2(-23.0f, 20.0f), Vec2(23.0f, 20.0f), Vec2(19.0f, -12.0f),
                           Vec2(0.0f, -27.0f), Vec2(-19.0f, -12.0f)};
    art->drawSolidPoly(shield, 5, Color4F(0.62f, 0.69f, 0.67f, 1.0f));
    art->drawLine(Vec2(-11.0f, 3.0f), Vec2(11.0f, 3.0f), Color4F(0.24f, 0.38f, 0.36f, 1.0f), 4.0f);
    art->drawLine(Vec2(0.0f, 14.0f), Vec2(0.0f, -9.0f), Color4F(0.24f, 0.38f, 0.36f, 1.0f), 4.0f);
}

void drawChoiceManaCharm(DrawNode* art)
{
    art->drawCircle(Vec2::ZERO, 25.0f, 0.0f, 28, false, CRYSTAL, 3.0f);
    const Vec2 rune[] = {Vec2(0.0f, 20.0f), Vec2(15.0f, 0.0f), Vec2(0.0f, -20.0f), Vec2(-15.0f, 0.0f)};
    art->drawSolidPoly(rune, 4, CRYSTAL);
    art->drawLine(rune[0], rune[2], Color4F(0.84f, 1.0f, 1.0f, 1.0f), 2.0f);
}

void drawResultTarget(DrawNode* art)
{
    const Color4F crosshair(1.0f, 0.65f, 0.55f, 1.0f);
    art->drawCircle(Vec2::ZERO, 20.0f, 0.0f, 32, false, crosshair, 3.5f);
    const Vec2 directions[] = {Vec2(1, 0), Vec2(-1, 0), Vec2(0, 1), Vec2(0, -1)};
    for (const auto& direction : directions)
        art->drawLine(direction * 13.0f, direction * 27.0f, crosshair, 3.5f);
    art->drawSolidCircle(Vec2::ZERO, 4.0f, 0.0f, 16, crosshair);
}

void drawResultCoin(DrawNode* art)
{
    art->drawSolidCircle(Vec2::ZERO, 25.0f, 0.0f, 32, Color4F(0.96f, 0.71f, 0.22f, 1.0f));
    art->drawCircle(Vec2::ZERO, 18.0f, 0.0f, 32, false, Color4F(0.60f, 0.34f, 0.08f, 1.0f), 2.5f);
    art->drawLine(Vec2(0.0f, -9.0f), Vec2(0.0f, 9.0f), Color4F(1.0f, 0.96f, 0.64f, 1.0f), 5.0f);
}

void drawResultCrystal(DrawNode* art)
{
    const Vec2 points[] = {Vec2(-25.0f, 8.0f), Vec2(-14.0f, 22.0f), Vec2(14.0f, 22.0f),
                           Vec2(25.0f, 8.0f), Vec2(0.0f, -26.0f)};
    art->drawSolidPoly(points, 5, Color4F(0.31f, 0.73f, 0.91f, 1.0f));
    art->drawSolidPoly(points, 4, Color4F(0.73f, 0.94f, 1.0f, 1.0f));
    const Color4F facet(0.17f, 0.47f, 0.65f, 1.0f);
    art->drawLine(Vec2(-9.0f, 8.0f), points[4], facet, 2.5f);
    art->drawLine(Vec2(9.0f, 8.0f), points[4], facet, 2.5f);
}

void drawClose(DrawNode* art)
{
    art->drawSolidCircle(Vec2::ZERO, 23.0f, 0.0f, 24, Color4F(.20f, .25f, .22f, 1));
    const Color4F color(.91f, .83f, .65f, 1);
    art->drawLine(Vec2(-10.0f, -10.0f), Vec2(10.0f, 10.0f), color, 3.0f);
    art->drawLine(Vec2(-10.0f, 10.0f), Vec2(10.0f, -10.0f), color, 3.0f);
}

void drawGear(DrawNode* art)
{
    for (int i = 0; i < 8; ++i)
    {
        const float angle = i * 0.785398f;
        const Vec2 direction(cosf(angle), sinf(angle));
        art->drawLine(direction * 12.0f, direction * 17.0f, Color4F::WHITE, 4.0f);
    }
    art->drawCircle(Vec2::ZERO, 10.0f, 0.0f, 20, false, Color4F::WHITE);
    art->drawSolidCircle(Vec2::ZERO, 3.0f, 0.0f, 12, Color4F::WHITE);
}

void drawPickupCoin(DrawNode* art)
{
    art->drawSolidCircle(Vec2::ZERO, 7.0f, 0.0f, 16, Color4F(0.95f, 0.65f, 0.12f, 1.0f));
    art->drawCircle(Vec2::ZERO, 5.0f, 0.0f, 16, false, Color4F(1.0f, 0.88f, 0.35f, 1.0f), 1.5f);
}

void drawPickupPopupCoin(DrawNode* art)
{
    art->drawSolidCircle(Vec2::ZERO, 8.0f, 0.0f, 16, Color4F(0.95f, 0.65f, 0.12f, 1.0f));
    art->drawCircle(Vec2::ZERO, 6.0f, 0.0f, 16, false, Color4F(1.0f, 0.88f, 0.35f, 1.0f), 1.5f);
}
}  // namespace IconArt

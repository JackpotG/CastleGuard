#include "UI/CastleDefenseView.h"
#include "Scene/CastleWorldLayout.h"
#include "UI/HudFrames.h"
#include "UI/IconView.h"

#include <algorithm>
#include <cmath>

using namespace ax;

namespace
{
constexpr float CRYSTAL_HEIGHT = 67.0f;
constexpr float CRYSTAL_GLOW_RADIUS = 19.0f;
constexpr float TOWER_FOOTPRINT_WIDTH = 70.0f;

void drawRuneTower(DrawNode& art, const Vec2& base, float scale, bool reinforced)
{
    const auto point = [&](float x, float y) { return base + Vec2(x, y) * scale; };
    const Color4F mortar(.29f, .33f, .35f, 1);
    const Color4F stone(.45f, .49f, .51f, 1);
    const Color4F lightStone(.62f, .65f, .64f, 1);
    const Color4F bronze(.67f, .54f, .32f, 1);
    const Color4F rune(.63f, .85f, .86f, 1);

    const Vec2 shadow[]{point(-35, -4), point(-25, 9), point(29, 9), point(35, -5),
                        point(22, -13), point(-25, -13)};
    art.drawSolidPoly(shadow, 6, Color4F(.22f, .26f, .27f, .34f));
    const Vec2 footing[]{point(-31, -3), point(31, -3), point(31, 5), point(-31, 5)};
    art.drawSolidPoly(footing, 4, mortar);
    const Vec2 plinth[]{point(-31, 5), point(31, 5), point(23, 13), point(-23, 13)};
    art.drawSolidPoly(plinth, 4, lightStone);

    const Vec2 column[]{point(-22, 8), point(22, 8), point(18, 42), point(-18, 42)};
    art.drawSolidPoly(column, 4, stone);
    const Vec2 pilaster[]{point(13, 8), point(22, 8), point(18, 42), point(10, 42)};
    art.drawSolidPoly(pilaster, 4, Color4F(.38f, .42f, .44f, 1));
    art.drawLine(point(-19, 19), point(19, 19), mortar, 1.5f * scale);
    art.drawLine(point(-19, 33), point(17, 33), mortar, 1.5f * scale);
    const Vec2 inset[]{point(-8, 25), point(0, 38), point(8, 25), point(0, 15)};
    art.drawSolidPoly(inset, 4, mortar);
    const Vec2 insignia[]{point(-3, 25), point(0, 30), point(3, 25), point(0, 21)};
    art.drawSolidPoly(insignia, 4, rune);

    const Vec2 cap[]{point(-23, 38), point(23, 38), point(26, 47),
                     point(17, 53), point(-17, 53), point(-26, 47)};
    art.drawSolidPoly(cap, 6, lightStone);
    art.drawLine(point(-23, 39), point(23, 39), mortar, 2 * scale);
    art.drawLine(point(-23, 46), point(23, 46), bronze, 2.5f * scale);
    for (float side : {-1.0f, 1.0f})
    {
        const Vec2 bracket[]{point(side * 9, 51), point(side * 19, 49), point(side * 21, 63), point(side * 15, 61)};
        art.drawSolidPoly(bracket, 4, stone);
        art.drawLine(bracket[2], bracket[3], bronze, 2 * scale);
    }
    if (reinforced)
    {
        art.drawLine(point(-24, 8), point(24, 8), bronze, 2.5f * scale);
        art.drawLine(point(-18, 11), point(-15, 37), bronze, 2.5f * scale);
        art.drawLine(point(18, 11), point(15, 37), bronze, 2.5f * scale);
    }

    const auto core = point(0, CRYSTAL_HEIGHT);
    art.drawSolidCircle(core, CRYSTAL_GLOW_RADIUS * scale, 0, 20,
                        Color4F(.49f, .76f, .75f, reinforced ? .29f : .17f));
    const Vec2 crystal[]{point(0, 85), point(13, 70), point(9, 60), point(0, 54),
                         point(-9, 60), point(-13, 70)};
    art.drawSolidPoly(crystal, 6, Color4F(.25f, .50f, .57f, 1));
    const Vec2 facet[]{crystal[0], core, crystal[3], crystal[5]};
    art.drawSolidPoly(facet, 4, Color4F(.47f, .77f, .79f, 1));
    art.drawPoly(crystal, 6, true, rune, 1.8f * scale);
}
}

void CastleDefenseView::init(Node* worldRoot, Node* battleRoot)
{
    // The wall stays visible in the city. Lava stays behind battlefield actors.
    _towers = DrawNode::create();
    worldRoot->addChild(_towers, 2);
    _lava = DrawNode::create();
    battleRoot->addChild(_lava, 1);
    _bolts = Node::create();
    battleRoot->addChild(_bolts, 4);
}
void CastleDefenseView::layout(const Rect& field, const Vec2& wall, bool oblique)
{
    _field = field;
    _wall = wall;
    _oblique = oblique;
    drawFacilities();
}
float CastleDefenseView::towerScale() const
{
    if (!_oblique)
        return std::clamp(_field.size.width / 720.0f, .72f, 1.2f) * .52f;

    const auto deck = castle_world_layout::cornerTowerDeck(_field, _wall.y, false);
    return std::min({1.0f, deck.size.width * .80f / TOWER_FOOTPRINT_WIDTH,
                     deck.size.height * .58f / (CRYSTAL_HEIGHT + CRYSTAL_GLOW_RADIUS)});
}

Vec2 CastleDefenseView::towerBase(int index) const
{
    if (_oblique)
    {
        const auto deck = castle_world_layout::cornerTowerDeck(_field, _wall.y, index == 1);
        return {deck.getMidX(), deck.getMinY() + deck.size.height * .37f};
    }

    // The side-view keep stands at the left edge. Place towers on either side of it.
    const float x = index == 0 ? _wall.x - 24 : _wall.x - 88;
    return {std::max(x, _field.getMinX() + 40 * towerScale()), _wall.y};
}

SpellPoint CastleDefenseView::towerMuzzle(int index) const
{
    const auto base = towerBase(index);
    return {base.x, base.y + CRYSTAL_HEIGHT * towerScale()};
}
void CastleDefenseView::setFacilities(int towers, float lavaWidth)
{
    towers = std::clamp(towers, 0, 2);
    if (towers == _towerCount && lavaWidth == _lavaWidth) return;
    _towerCount = towers;
    _lavaWidth = lavaWidth;
    drawFacilities();
}

void CastleDefenseView::drawFacilities()
{
    _towers->clear();
    const float scale = towerScale();
    for (int i = 0; i < _towerCount; ++i)
        drawRuneTower(*_towers, towerBase(i), scale, _towerCount == 2);

    _lava->clear();
    if (_lavaWidth > 0)
    {
        const float inset = std::min(4.0f, _lavaWidth * .1f);
        const Vec2 lo = _oblique ? Vec2(_field.getMinX() + 5, _wall.y + inset) : _wall + Vec2(inset, -8);
        const Vec2 hi = _oblique ? Vec2(_field.getMaxX() - 5, _wall.y + _lavaWidth) : _wall + Vec2(_lavaWidth, 16);
        const float intensity = std::clamp(_lavaWidth / 120.0f, 0.0f, 1.0f);
        _lava->drawSolidRect(lo, hi, Color4F(.39f + .11f * intensity, .10f + .04f * intensity, .04f, .90f));
        _lava->drawRect(lo, hi, Color4F(.95f, .39f, .08f, 1), 3);
        for (float x = lo.x + 14; x < hi.x; x += 26)
            for (float y = lo.y + 10; y < hi.y; y += 20)
                _lava->drawSolidCircle(Vec2(x, y), 4, 0, 8, Color4F(1, .61f, .13f, .85f));
    }
}

void CastleDefenseView::clearProjectiles()
{
    for (auto* bolt : _boltPool)
        bolt->setVisible(false);
}

void CastleDefenseView::drawProjectiles(const std::vector<MagicBolt>& bolts)
{
    while (_boltPool.size() < bolts.size())
    {
        auto* view = IconView::create();
        view->show(HudFrames::MAGIC_BOLT);
        _bolts->addChild(view);
        _boltPool.push_back(view);
    }
    for (size_t index = 0; index < _boltPool.size(); ++index)
    {
        auto* view = _boltPool[index];
        if (index >= bolts.size())
        {
            view->setVisible(false);
            continue;
        }
        const auto& bolt = bolts[index];
        view->setVisible(true);
        view->setPosition(Vec2(bolt.position.x, bolt.position.y));
        // 弹图朝 +x、拖尾朝 -x；Axmol 的旋转角顺时针为正，所以取飞行方向角的相反数。
        view->setRotation(-std::atan2(bolt.direction.y, bolt.direction.x) * (180.0f / 3.14159265f));
    }
}

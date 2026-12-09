#include "UI/CastleDefenseView.h"

using namespace ax;

void CastleDefenseView::init(Node* root)
{
    _facilities = DrawNode::create();
    root->addChild(_facilities, 1);
    _bolts = DrawNode::create();
    root->addChild(_bolts, 4);
}
void CastleDefenseView::layout(const Rect& field, const Vec2& wall, bool oblique)
{
    _field = field;
    _wall = wall;
    _oblique = oblique;
    _dirty = true;
}
SpellPoint CastleDefenseView::towerPosition(int index) const
{
    if (!_oblique) return {_wall.x - 24, _wall.y + 20 + index * 60};
    return {index == 0 ? _field.getMinX() + 35 : _field.getMaxX() - 35, _wall.y + 20};
}
void CastleDefenseView::clear()
{
    if (_facilities) _facilities->clear();
    if (_bolts) _bolts->clear();
    _dirty = true;
}
void CastleDefenseView::refresh(const CastleDefenseModel& model)
{
    if (!_facilities) return;
    const auto& stats = model.stats();
    if (_dirty || stats.towers != _drawn.towers || stats.lavaWidth != _drawn.lavaWidth)
    {
        _facilities->clear();
        if (stats.lavaWidth > 0)
        {
            const Vec2 lo = _oblique ? Vec2(_field.getMinX() + 5, _wall.y + 4) : _wall + Vec2(4, -8);
            const Vec2 hi = _oblique ? Vec2(_field.getMaxX() - 5, _wall.y + stats.lavaWidth) : _wall + Vec2(stats.lavaWidth, 16);
            _facilities->drawSolidRect(lo, hi, Color4F(.50f, .12f, .04f, .90f));
            _facilities->drawRect(lo, hi, Color4F(.95f, .39f, .08f, 1), 3);
            for (float x = lo.x + 14; x < hi.x; x += 26)
                for (float y = lo.y + 10; y < hi.y; y += 20)
                    _facilities->drawSolidCircle(Vec2(x, y), 4, 0, 8, Color4F(1, .61f, .13f, .85f));
        }
        for (int i = 0; i < stats.towers; ++i)
        {
            const auto p = towerPosition(i);
            const Vec2 c(p.x, p.y);
            _facilities->drawSolidRect(c + Vec2(-15, -20), c + Vec2(15, 8), Color4F(.22f, .27f, .35f, 1));
            _facilities->drawRect(c + Vec2(-15, -20), c + Vec2(15, 8), Color4F(.64f, .63f, .50f, 1), 2);
            const Vec2 crystal[]{c + Vec2(0, 25), c + Vec2(10, 9), c + Vec2(0, -2), c + Vec2(-10, 9)};
            _facilities->drawSolidPoly(crystal, 4, Color4F(.41f, .78f, 1, 1));
            _facilities->drawPoly(crystal, 4, true, Color4F(.81f, .96f, 1, 1), 2);
        }
        _drawn = stats;
        _dirty = false;
    }
    _bolts->clear();
    for (const auto& bolt : model.bolts())
    {
        const Vec2 p(bolt.position.x, bolt.position.y);
        _bolts->drawSolidCircle(p, 8, 0, 12, Color4F(.25f, .57f, 1, .3f));
        _bolts->drawSolidCircle(p, 4, 0, 12, Color4F(.73f, .92f, 1, 1));
    }
}

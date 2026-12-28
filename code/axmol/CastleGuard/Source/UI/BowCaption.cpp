#include "UI/BowCaption.h"

using namespace ax;
using namespace bow_motion;

namespace
{
constexpr float captionCenter = 135.f;
const Vec2 halfText(92.f, 18.f);
}

void BowCaption::init(Node* world, int z)
{
    _root = Node::create();
    _root->setCascadeOpacityEnabled(true);
    world->addChild(_root, z);
    _root->setVisible(false);
    for (auto& shade : _shade) shade.init(_root, "oath-glow-shade");
    _shade[0].show(0, 0, 13.17f, 2.52f, 0, .39f);
    _shade[1].show(0, 0, 7.7f, 1.85f, 0, .48f);
    _title[0].init(_root, "oath-divine", 2);
    _title[1].init(_root, "oath-auto", 2);
    _lines = DrawNode::create();
    _root->addChild(_lines, 1);
    for (auto& star : _glint) star.init(_root, "oath-star", 2);
}

Node* BowCaption::createFlightLayer(Node* projectiles)
{
    // 只裁玩家的飞箭。怪物、技能和场景的触摸区域均不经过这个遮罩。
    _mask = DrawNode::create();
    _mask->setPosition(_root->getPosition());
    _mask->setScale(_root->getScaleX());
    _mask->setVisible(_root->isVisible());
    _mask->drawSolidRect(-halfText, halfText, Color4F::WHITE);
    auto* clip = ClippingNode::create(_mask);
    clip->setInverted(true);
    projectiles->addChild(clip);
    return clip;
}

void BowCaption::layout(Vec2 pivot, float scale)
{
    _root->setPosition(pivot + Vec2(0, captionCenter * scale));
    _root->setScale(scale);
    if (_mask)
    {
        _mask->setPosition(_root->getPosition());
        _mask->setScale(scale);
    }
}

Rect BowCaption::textBounds() const
{
    if (!_root->isVisible()) return Rect::ZERO;
    const auto half = halfText * _root->getScaleX();
    const auto center = _root->getPosition();
    return {center.x - half.x, center.y - half.y, 2 * half.x, 2 * half.y};
}

void BowCaption::update(float dt, bool visible, bool automatic)
{
    const auto opacity = static_cast<uint8_t>(255 * _time.advance(dt, visible, automatic));
    _root->setVisible(opacity > 0);
    if (_mask) _mask->setVisible(opacity > 0);
    if (!opacity) return;
    _root->setOpacity(opacity);
    _title[automatic ? 0 : 1].hide();
    _title[automatic ? 1 : 0].show();
    const float enter = ease(0, .44f, _time.elapsed);
    if (enter == _enter) return;
    _enter = enter;
    _lines->clear();
    const float reach = 55 + 77 * enter;
    for (int i = 0; i < 2; ++i)
    {
        const float side = i ? 1.f : -1.f;
        const float center = side * 108.6f;
        const Vec2 first = Vec2(5.9f, 0).rotateByAngle(Vec2::ZERO, -pi * .5f * enter);
        const Vec2 second(-first.y, first.x);
        const Vec2 mid(center, 0);
        const Vec2 diamond[] = {mid + first, mid + second, mid - first, mid - second};
        _lines->drawSolidPoly(diamond, 4, {1, .88f, .54f, 1});
        for (int j = 0; j < 24; ++j)
        {
            const float x = 114 + reach * j / 24;
            _lines->drawSolidRect({side * x, -1}, {side * (x + reach / 24), 1},
                                  {1.f, .9f, .59f, 1 - j / 24.f});
        }
        _glint[i].star(side * (106 + 106 * enter), 0, 9.f, std::sin(pi * enter));
    }
}

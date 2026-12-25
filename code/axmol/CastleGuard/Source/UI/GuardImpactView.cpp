#include "UI/GuardImpactView.h"

#include "UI/KingdomArt.h"
#include "UI/PanelArt.h"
#include <algorithm>
#include <cmath>

using namespace ax;
using Kind = MonsterGuard::Kind;

void GuardImpactView::init(Node* parent, int z)
{
    _root = Node::create();
    _root->setCascadeOpacityEnabled(true);
    parent->addChild(_root, z);
    for (auto& chip : _chips)
    {
        chip = PanelArt::createSolid();
        _root->addChild(chip);
    }
    _point = KingdomArt::place(_root, "arrow-point", 0, 0, 1);
    _fletching = KingdomArt::place(_root, "arrow-fletching", 0, 0, 1);
    _rune = KingdomArt::place(_root, "veil-rune");
    clear();
}

void GuardImpactView::clear()
{
    _remaining = 0;
    _root->setVisible(false);
}

void GuardImpactView::play(MonsterGuard::Impact impact, Vec2 center, float scale)
{
    _impact = impact;
    const bool wood = impact.kind == Kind::Wood;
    const bool seal = impact.kind == Kind::Seal;
    _remaining = _duration = seal ? (impact.broken ? .56f : .37f) : (impact.broken ? .43f : .18f);
    _root->setPosition(center);
    _root->setScale(scale);
    _root->setVisible(true);
    _point->setVisible(seal && impact.blocked);
    _fletching->setVisible(seal && impact.blocked);
    _rune->setVisible(seal && impact.broken);
    const auto tint = seal ? Color3B(59,230,255) : wood ? Color3B(191,97,34) : Color3B(255,191,67);
    for (size_t i = 0; i < _chips.size(); ++i)
    {
        auto* chip = _chips[i];
        chip->setColor(i % 2 ? tint : seal ? Color3B(222,255,255) : Color3B(255,226,138));
        const float width = (wood ? 3.6f : 2.3f) * (impact.broken ? 1.f : .55f);
        const float length = (impact.broken ? 8 : 4) + i % 4;
        chip->setScale(width / chip->getTextureRect().size.width, length / chip->getTextureRect().size.height);
    }
    advance(0);
}

void GuardImpactView::advance(float dt)
{
    if (_remaining <= 0) return;
    if ((_remaining -= dt) <= 0) { clear(); return; }
    const float t = 1 - _remaining / _duration;
    _root->setOpacity(static_cast<uint8_t>(255 * (1 - t * t)));
    const float radius = 3 + (_impact.broken ? 33 : 17) * t * (2 - t);
    const float drift = _impact.kind == Kind::Wood ? 14 * t - 38 * t * t : 14 * t;
    for (size_t i = 0; i < _chips.size(); ++i)
    {
        const float angle = i * 6.2831853f / _chips.size() + .2f;
        _chips[i]->setPosition(Vec2(std::sin(angle) * radius, std::cos(angle) * radius + drift));
        _chips[i]->setRotation(AX_RADIANS_TO_DEGREES(angle) + (_impact.broken ? 150 * t : 0));
    }
    if (_point->isVisible())
    {
        _point->setPosition(-24 * t, -21 + 27 * t - 50 * t * t);
        _point->setRotation(-138 * t);
        _point->setScale(.22f);
        _fletching->setPosition(28 * t, -21 - 6 * t - 43 * t * t);
        _fletching->setRotation(-159 * t);
        _fletching->setScale(.22f);
    }
    if (_rune->isVisible())
    {
        _rune->setScale(.17f + .19f * t);
        _rune->setPositionY(12 + 39 * t);
    }
}

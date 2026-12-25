#include "UI/WallImpactView.h"
#include "Battle/MonsterParts.h"
#include "UI/IconView.h"

#include <algorithm>

using namespace ax;

namespace
{
constexpr float duration = .23f;

Color3B hue(MonsterAction action)
{
    switch (action)
    {
    case MonsterAction::Seal:
    case MonsterAction::Haunt: return {95, 226, 255};
    case MonsterAction::Shear: return {255, 112, 192};
    case MonsterAction::Shoot: return {208, 141, 255};
    case MonsterAction::Smash:
    case MonsterAction::Detonate:
    case MonsterAction::WingBolt:
    case MonsterAction::CrownVolley: return {255, 116, 34};
    default: return {255, 191, 82};
    }
}
}  // namespace

void WallImpactView::init(Node* world)
{
    _layer = Node::create();
    world->addChild(_layer, 2);
}

void WallImpactView::prepare(Burst& b)
{
    b.root = Node::create();
    _layer->addChild(b.root);
    const auto add = [&](const char* frame) {
        auto* image = IconView::create();
        image->show(frame);
        b.root->addChild(image);
        return image;
    };
    b.glow = add(monster_parts::light);
    b.star = add(monster_parts::spark);
    b.star->setColor({255, 248, 201});
    b.star->setRotation(17);
    for (auto*& chip : b.chips) chip = add(monster_parts::ray);
}

void WallImpactView::strike(const Vec2& point, MonsterAction action)
{
    auto& b = _bursts[_next];
    _next = (_next + 1) % _bursts.size();
    if (!b.root) prepare(b);
    b.time = 0;
    b.root->setPosition(point);
    b.root->setVisible(true);
    const bool heavy = action == MonsterAction::Smash || action == MonsterAction::Detonate ||
                       action == MonsterAction::CrownVolley;
    b.root->setScale(heavy ? 1.22f : .84f);
    b.glow->setColor(hue(action));
    for (auto* chip : b.chips) chip->setColor(hue(action));
    sample(b);
}

void WallImpactView::sample(Burst& b)
{
    const float t = b.time / duration;
    const float fade = 1 - t;
    b.glow->setScale(.85f + t, .65f + .2f * t);
    b.glow->setOpacity(static_cast<uint8_t>(229 * fade * fade));
    b.star->setScale(.94f * fade, .8f * fade);
    b.star->setOpacity(static_cast<uint8_t>(255 * fade * fade));
    for (int i = 0; i < 4; ++i)
    {
        auto* chip = b.chips[i];
        const float side = i < 2 ? -1.f : 1.f;
        const float dx = (i == 0 || i == 3) ? 26.f : 13.f;
        const float dy = (i == 0 || i == 3) ? 16.f : 29.f;
        chip->setPosition(side * dx * (.18f + .82f * t), dy * t - 18 * t * t);
        chip->setRotation(side * (dx * 2.9f + t * 46));
        chip->setOpacity(static_cast<uint8_t>(250 * fade));
        chip->setScale(.3f * fade, .23f * fade);
    }
}

void WallImpactView::advance(float seconds)
{
    for (auto& b : _bursts)
    {
        if (!b.root || !b.root->isVisible()) continue;
        b.time += seconds;
        if (b.time >= duration) b.root->setVisible(false);
        else sample(b);
    }
}

void WallImpactView::clear()
{
    for (auto& b : _bursts)
        if (b.root) b.root->setVisible(false);
    _next = 0;
}

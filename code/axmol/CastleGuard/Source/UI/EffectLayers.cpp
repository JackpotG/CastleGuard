#include "UI/EffectLayers.h"
#include "UI/KingdomArt.h"

#include <algorithm>

void EffectLayers::init(ax::Node* parent, int z)
{
    _root = ax::Node::create();
    parent->addChild(_root, z);
}

void EffectLayers::draw(std::string_view key, ax::Vec2 position, float sx, float sy,
                        float angle, float opacity, uint32_t tint)
{
    if (opacity < .004f || std::abs(sx) < .001f || std::abs(sy) < .001f) return;
    if (_used == _parts.size())
    {
        auto* sprite = ax::Sprite::create();
        _root->addChild(sprite);
        _parts.push_back({sprite, {}});
    }
    auto& part = _parts[_used++];
    auto* sprite = part.sprite;
    if (part.frame != key)
    {
        KingdomArt::frame(sprite, key);
        part.frame = key;
        part.unit = sprite->getScaleX();
    }
    sprite->setVisible(true);
    sprite->setPosition(position);
    sprite->setRotation(AX_RADIANS_TO_DEGREES(angle));
    sprite->setScale(part.unit * sx, part.unit * sy);
    sprite->setOpacity(static_cast<uint8_t>(std::min(1.f, opacity) * 255 + .5f));
    sprite->setColor(ax::Color3B((tint >> 16) & 255, (tint >> 8) & 255, tint & 255));
}

void EffectLayers::finish()
{
    for (size_t i = _used; i < _visible; ++i) _parts[i].sprite->setVisible(false);
    _visible = _used;
    _used = 0;
}

void EffectLayers::clear()
{
    _visible = std::max(_visible, _used);
    _used = 0;
    finish();
}

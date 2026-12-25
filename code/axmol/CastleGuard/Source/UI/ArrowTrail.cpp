#include "UI/ArrowTrail.h"

#include "UI/KingdomArt.h"

#include <algorithm>
#include <cmath>

void ArrowTrail::launch(ax::Node* arrow, int count, float interval)
{
    if (!_light) _light = KingdomArt::place(arrow, "shot-trail", 0, 0, -1);
    const float power = std::clamp(interval / .65f, .38f, 1.f);
    const float weight = 1.f / std::sqrt(static_cast<float>(std::max(1, count)));
    _light->setVisible(true);
    _light->setOpacity(static_cast<uint8_t>((138.f + 105.f * power) * weight));
    _light->setScaleY(.32f + .18f * weight);
    _length = 60.f;
    _target = 85.f + 68.f * power * weight;
    _light->setScaleX(_length / _light->getContentSize().width);
}

void ArrowTrail::travel(const ax::Vec2& displacement)
{
    if (!_light || _length >= _target) return;
    const float scale = std::max(.01f, _light->getParent()->getScaleX());
    _length = std::min(_target, _length + displacement.length() / scale);
    _light->setScaleX(_length / _light->getContentSize().width);
}

void ArrowTrail::hide()
{
    if (_light) _light->setVisible(false);
    _target = 0;
}

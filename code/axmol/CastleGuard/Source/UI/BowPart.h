#pragma once

#include "UI/KingdomArt.h"
#include "UI/BowMotion.h"

// 画稿和 C++ 之间的坐标边界。保留图集原点和密度，旋转沿用画稿的顺时针弧度。
class BowPart
{
public:
    void init(ax::Node* parent, std::string_view key, int z = 0)
    {
        _sprite = KingdomArt::place(parent, key, 0, 0, z);
        _scale = _sprite->getScaleX();
        _sprite->setVisible(false);
    }
    void frame(std::string_view prefix, int index)
    {
        if (_index == index && _prefix == prefix) return;
        _prefix = prefix;
        _index = index;
        KingdomArt::frame(_sprite, std::string(prefix) + std::to_string(index));
        _scale = _sprite->getScaleX();
    }
    void hide() { if (_sprite) _sprite->setVisible(false); }
    void show(float x = 0, float y = 0, float sx = 1, float sy = 1, float angle = 0, float alpha = 1)
    {
        if (alpha < .004f) { hide(); return; }
        _sprite->setVisible(true);
        _sprite->setPosition(x, -y);
        _sprite->setScale(sx * _scale, sy * _scale);
        _sprite->setRotation(angle * bow_motion::degrees);
        _sprite->setOpacity(static_cast<uint8_t>(255 * bow_motion::saturate(alpha)));
    }
    void star(float x, float y, float radius, float alpha)
    {
        show(x, y, radius / 8, radius / 8, 0, alpha);
    }

private:
    ax::Sprite* _sprite = nullptr;
    float _scale = 1;
    std::string_view _prefix;
    int _index = -1;
};

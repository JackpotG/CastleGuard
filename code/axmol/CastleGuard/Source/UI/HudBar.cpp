#include "UI/HudBar.h"

#include <algorithm>

using namespace ax;

namespace
{
// 引擎自带的白色纹理是 2×2，方块用整张纹理，再靠缩放拉成想要的尺寸。
constexpr float WHITE_TEXTURE_SIZE = 2.0f;

Sprite* makeQuad(Node* parent, int z, const Color4F& color)
{
    auto* quad = Sprite::create();
    quad->setTextureRect(Rect(0.0f, 0.0f, WHITE_TEXTURE_SIZE, WHITE_TEXTURE_SIZE));
    quad->setAnchorPoint(Vec2::ZERO);
    quad->setColor(Color3B(static_cast<uint8_t>(color.r * 255.0f + 0.5f),
                           static_cast<uint8_t>(color.g * 255.0f + 0.5f),
                           static_cast<uint8_t>(color.b * 255.0f + 0.5f)));
    quad->setOpacity(static_cast<uint8_t>(color.a * 255.0f + 0.5f));
    parent->addChild(quad, z);
    return quad;
}

void placeQuad(Sprite* quad, float x, float y, float width, float height)
{
    quad->setPosition(Vec2(x, y));
    quad->setScale(std::max(width, 0.0f) / WHITE_TEXTURE_SIZE, std::max(height, 0.0f) / WHITE_TEXTURE_SIZE);
}
}  // namespace

HudBar* HudBar::create(const Style& style)
{
    auto* bar = new HudBar();
    if (bar->init(style))
    {
        bar->autorelease();
        return bar;
    }
    delete bar;
    return nullptr;
}

bool HudBar::init(const Style& style)
{
    if (!Node::init())
        return false;
    _style = style;
    _back = makeQuad(this, 0, style.back);
    _fill = makeQuad(this, 1, _fillColor);
    for (auto& edge : _edges)
        edge = makeQuad(this, 2, style.border);
    return true;
}

void HudBar::setBarSize(const Size& size)
{
    if (size.equals(_size))
        return;
    _size = size;
    applyGeometry();
    applyFill();
}

void HudBar::setFill(float ratio, const Color4F& color)
{
    ratio = std::clamp(ratio, 0.0f, 1.0f);
    if (ratio == _ratio && color == _fillColor)
        return;
    const bool colorChanged = !(color == _fillColor);
    _ratio = ratio;
    _fillColor = color;
    if (colorChanged)
    {
        _fill->setColor(Color3B(static_cast<uint8_t>(color.r * 255.0f + 0.5f),
                                static_cast<uint8_t>(color.g * 255.0f + 0.5f),
                                static_cast<uint8_t>(color.b * 255.0f + 0.5f)));
        _fill->setOpacity(static_cast<uint8_t>(color.a * 255.0f + 0.5f));
    }
    applyFill();
}

void HudBar::applyGeometry()
{
    const float w = _size.width;
    const float h = _size.height;
    const float t = _style.borderWidth;
    placeQuad(_back, 0.0f, 0.0f, w, h);
    placeQuad(_edges[0], -t * 0.5f, -t * 0.5f, w + t, t);
    placeQuad(_edges[1], -t * 0.5f, h - t * 0.5f, w + t, t);
    placeQuad(_edges[2], -t * 0.5f, t * 0.5f, t, h - t);
    placeQuad(_edges[3], w - t * 0.5f, t * 0.5f, t, h - t);
}

void HudBar::applyFill()
{
    const float inset = _style.fillInset;
    const float width = (_size.width - inset * 2.0f) * _ratio;
    _fill->setVisible(width > 0.0f);
    placeQuad(_fill, inset, inset, width, _size.height - inset * 2.0f);
}

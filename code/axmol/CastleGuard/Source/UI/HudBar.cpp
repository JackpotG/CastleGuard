#include "UI/HudBar.h"

#include "UI/PanelArt.h"

#include <algorithm>

using namespace ax;

namespace
{
// 方块取自面板页图集里的白色贴片（和面板、按钮的纯色底共用一张纹理，能与它们合批），靠缩放拉成想要的尺寸。
Sprite* makeQuad(Node* parent, int z, const Color4F& color)
{
    auto* quad = PanelArt::createSolid();
    if (!quad) return nullptr;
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
    const Size source = quad->getTextureRect().size;
    quad->setPosition(Vec2(x, y));
    quad->setScale(std::max(width, 0.0f) / source.width, std::max(height, 0.0f) / source.height);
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
    if (!_back) return true;
    _fill = makeQuad(this, 1, _fillColor);
    if (_style.gilded)
    {
        _rim = PanelArt::create();
        addChild(_rim, 2);
    }
    else
        for (auto& edge : _edges)
            edge = makeQuad(this, 2, style.border);
    return true;
}

void HudBar::setBarSize(const Size& size)
{
    if (!_back || size.equals(_size))
        return;
    _size = size;
    applyGeometry();
    applyFill();
}

void HudBar::setFill(float ratio, const Color4F& color)
{
    if (!_fill) return;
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
    if (_rim)
    {
        const float edge = h * .34f;
        _rim->clear();
        _rim->image("meter-rim", {-edge, -edge * .5f, w + 2 * edge, h + edge}, {11, 6});
        return;
    }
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

#include "UI/PanelArt.h"

#include "UI/IconSheet.h"

#include <cmath>

using namespace ax;

namespace
{
constexpr char SOLID[] = "panel/solid";
constexpr float SOLID_SAMPLE = 4.0f;

Color3B asRgb(const Color4F& color)
{
    return Color3B(Color4B(color));
}
}

void PanelArt::clear()
{
    for (std::size_t index = 0; index < _used; ++index)
        _sprites[index]->setVisible(false);
    _used = 0;
}

Sprite* PanelArt::takeSprite(const char* frame, const Vec2& center, const Color4F& color)
{
    if (!IconSheet::load(IconSheet::PAGE_PANEL)) return nullptr;
    auto* spriteFrame = SpriteFrameCache::getInstance()->getSpriteFrameByName(frame);
    if (!spriteFrame) return nullptr;

    if (_used == _sprites.size())
    {
        auto* sprite = Sprite::create();
        addChild(sprite, -1);
        _sprites.push_back(sprite);
    }

    auto* sprite = _sprites[_used++];
    sprite->setSpriteFrame(spriteFrame);
    sprite->setPosition(center);
    sprite->setColor(asRgb(color));
    sprite->setOpacity(Color4B(color).a);
    sprite->setVisible(true);
    return sprite;
}

void PanelArt::bar(const Vec2& center, const Size& size, const Color4F& color, float rotation)
{
    if (size.width <= 0.0f || size.height <= 0.0f) return;
    auto* sprite = takeSprite(SOLID, center, color);
    if (!sprite) return;

    // Sample the opaque center so stretching a large panel cannot stretch the transparent gutter.
    const auto rect = sprite->getTextureRect();
    const auto origin = rect.origin + (rect.size - Size(SOLID_SAMPLE, SOLID_SAMPLE)) * 0.5f;
    sprite->setTextureRect(Rect(origin.x, origin.y, SOLID_SAMPLE, SOLID_SAMPLE));
    sprite->setScale(size.width / SOLID_SAMPLE, size.height / SOLID_SAMPLE);
    sprite->setRotation(rotation);
}

void PanelArt::fill(const Vec2& low, const Vec2& high, const Color4F& color)
{
    bar((low + high) * 0.5f, Size(high.x - low.x, high.y - low.y), color);
}

void PanelArt::border(const Vec2& low, const Vec2& high, const Color4F& color, float width)
{
    // The original DrawNode outline takes a radius for thick borders and uses a one-pixel line at 1.
    const float half = width == 1.0f ? 0.5f : width;
    fill(low - Vec2(half, half), Vec2(high.x + half, low.y + half), color);
    fill(Vec2(low.x - half, high.y - half), high + Vec2(half, half), color);
    fill(Vec2(low.x - half, low.y + half), Vec2(low.x + half, high.y - half), color);
    fill(Vec2(high.x - half, low.y + half), Vec2(high.x + half, high.y - half), color);
}

void PanelArt::line(const Vec2& from, const Vec2& to, const Color4F& color, float width)
{
    const Vec2 delta = to - from;
    bar((from + to) * 0.5f, Size(delta.length(), width), color,
        -AX_RADIANS_TO_DEGREES(std::atan2(delta.y, delta.x)));
}

void PanelArt::stamp(const char* frame, const Vec2& center, const Color4F& color)
{
    auto* sprite = takeSprite(frame, center, color);
    if (!sprite) return;
    sprite->setScale(1.0f / IconSheet::bakeScale(*IconSheet::find(frame)));
    sprite->setRotation(0.0f);
}

namespace panel_art
{
namespace
{
IconSheet::Entry piece(const char* frame, float half, bool tinted,
                      std::function<void(DrawNode*, const Color4F&)> paint)
{
    IconSheet::Entry entry;
    entry.frame = frame;
    entry.half = half;
    entry.tinted = tinted;
    entry.draw = std::move(paint);
    entry.page = IconSheet::PAGE_PANEL;
    return entry;
}

IconSheet::Entry disc(const char* frame, float radius, int sides)
{
    return piece(frame, radius + 3.0f, true, [=](DrawNode* node, const Color4F& tint) {
        node->drawSolidCircle(Vec2::ZERO, radius, 0, sides, tint);
    });
}

IconSheet::Entry ring(const char* frame, float radius, int sides, float width)
{
    return piece(frame, radius + 3.0f, true, [=](DrawNode* node, const Color4F& tint) {
        node->drawCircle(Vec2::ZERO, radius, 0, sides, false, tint, width);
    });
}

void restart(DrawNode* node, const Color4F&)
{
    node->drawCircle(Vec2::ZERO, 14.0f, 0, 22, false, Color4F(.91f, 1, .91f, 1), 3.0f);
    node->drawSolidTriangle(Vec2(-16, 10), Vec2(-1, 8), Vec2(-10, -3), Color4F::WHITE, Color4F::WHITE);
}

void next(DrawNode* node, const Color4F&)
{
    node->drawLine(Vec2(-14, 0), Vec2(16, 0), Color4F::WHITE, 4.0f);
    node->drawSolidTriangle(Vec2(17, 0), Vec2(2, 11), Vec2(2, -11), Color4F::WHITE, Color4F::WHITE);
}

void home(DrawNode* node, const Color4F&)
{
    node->drawSolidTriangle(Vec2(-17, 2), Vec2(18, 2), Vec2(0, 16), Color4F::WHITE, Color4F::WHITE);
    node->drawSolidRect(Vec2(-12, -15), Vec2(12, 2), Color4F::WHITE);
    node->drawSolidRect(Vec2(-3, -15), Vec2(4, -2), Color4F(.40f, .30f, .58f, 1));
}
}  // namespace

std::vector<IconSheet::Entry> sheetEntries()
{
    return {
        piece(SOLID, 6, true, [](DrawNode* node, const Color4F& tint) {
            node->drawSolidRect(Vec2(-4, -4), Vec2(4, 4), tint);
        }),
        disc(STUD, 2, 8), disc(LINK_JOINT, 3.5f, 12),
        disc(ICON_BACK, 25, 32), ring(ICON_RIM, 25, 32, 1.25f),
        disc(BADGE_BACK, 10, 20), ring(BADGE_RIM, 10, 20, 1.0f),
        piece(COMPARE_ARROW, 14, true, [](DrawNode* node, const Color4F& tint) {
            node->drawLine(Vec2(-10, 0), Vec2(10, 0), tint, 2);
            node->drawLine(Vec2(3, 7), Vec2(10, 0), tint, 2);
            node->drawLine(Vec2(3, -7), Vec2(10, 0), tint, 2);
        }),
        piece(RESTART, 22, false, restart), piece(NEXT, 22, false, next), piece(HOME, 22, false, home),
    };
}
}  // namespace panel_art

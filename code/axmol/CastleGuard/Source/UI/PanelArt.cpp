#include "UI/PanelArt.h"

#include "UI/IconSheet.h"
#include "UI/IconShapes.h"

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

Sprite* PanelArt::createSolid()
{
    auto* sprite = Sprite::create();
    auto* frame = IconSheet::load(IconSheet::PAGE_PANEL) ? SpriteFrameCache::getInstance()->getSpriteFrameByName(SOLID) : nullptr;
    if (frame)
    {
        sprite->setSpriteFrame(frame);
        // 只取不透明的中心：拉伸时不会把贴片四周透明的边带进来。
        const auto rect = sprite->getTextureRect();
        const auto origin = rect.origin + (rect.size - Size(SOLID_SAMPLE, SOLID_SAMPLE)) * 0.5f;
        sprite->setTextureRect(Rect(origin.x, origin.y, SOLID_SAMPLE, SOLID_SAMPLE));
    }
    else
    {
        sprite->setTextureRect(Rect(0.0f, 0.0f, 2.0f, 2.0f));
    }
    return sprite;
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

// 结算按钮上的三个图案。按钮底是饱和的绿或紫，图案用近白色；烘焙成 3 倍再缩小显示（图案在按钮上约 44 单位大），
// 圆弧和斜边才不会露出锯齿。每个图案都带一层下移的半透明影子，和底色分开；影子只投在互不重叠的部件上。
const Color4F GLYPH(0.97f, 1.0f, 0.97f, 1.0f);
const Color4F GLYPH_DETAIL(0.14f, 0.10f, 0.26f, 0.62f);  // 门窗：压在近白色上，透出一点紫灰
constexpr float GLYPH_BAKE = 3.0f;

// 重试：顺时针的回环箭头。圆弧从 -8 度（右侧偏下）顺时针绕一圈，停在 66 度（右上），那里接一个箭头，
// 箭头指向的缺口就是弧的起点；起点是圆头。弧的终点端面和箭头的底边是同一条径向线，两块不重叠。
void restart(DrawNode* node, const Color4F&)
{
    constexpr float RADIUS = 11.5f, THICKNESS = 5.2f, START = -8.0f, END = -294.0f;
    constexpr float HEAD_HALF = 8.0f, HEAD_LENGTH = 10.5f;
    const Vec2 center = Vec2::ZERO;
    auto body = icon_shapes::arcBand(center, RADIUS, THICKNESS, START, END, true, false);
    const Vec2 base = icon_shapes::polar(center, RADIUS, END + 360.0f);
    const Vec2 outward = (base - center).getNormalized();
    const Vec2 forward(outward.y, -outward.x);  // 顺时针的行进方向
    body.push_back({base - outward * HEAD_HALF, base + outward * HEAD_HALF, base + forward * HEAD_LENGTH});
    icon_shapes::paint(node, {icon_shapes::part(std::move(body), GLYPH)}, Vec2(0.0f, -1.8f));
}

// 下一关：向右的粗箭头。杆的左端是圆头，右端平接在箭头底边上。
void next(DrawNode* node, const Color4F&)
{
    using namespace icon_shapes;
    const auto shaft = roundedRect(Vec2(-17.0f, -2.8f), Vec2(3.0f, 2.8f), 2.8f, CORNER_BOTTOM_LEFT | CORNER_TOP_LEFT);
    const Polygon head{Vec2(3.0f, -11.5f), Vec2(19.5f, 0.0f), Vec2(3.0f, 11.5f)};
    paint(node, {part(shaft, GLYPH), part(head, GLYPH)}, Vec2(-1.25f, 0.0f));
}

// 王城、主页：带烟囱的小屋。屋顶比墙宽一圈，墙上有拱门和两扇窗，山墙上一个圆窗。
// 烟囱的底边贴着屋顶斜边，屋顶底边贴着墙顶，投影部件之间不重叠。
void home(DrawNode* node, const Color4F&)
{
    using namespace icon_shapes;
    const auto slope = [](float x) { return 18.5f - 17.5f / 19.0f * x; };  // 右侧屋顶斜边的高度
    const Polygon roof{Vec2(-19.0f, 1.0f), Vec2(19.0f, 1.0f), Vec2(0.0f, 18.5f)};
    const Polygon wall{Vec2(-14.0f, -16.0f), Vec2(14.0f, -16.0f), Vec2(14.0f, 1.0f), Vec2(-14.0f, 1.0f)};
    const Polygon chimney{Vec2(8.0f, slope(8.0f)), Vec2(12.5f, slope(12.5f)), Vec2(12.5f, 17.0f), Vec2(8.0f, 17.0f)};
    const Polygon eave{Vec2(-14.0f, -1.2f), Vec2(14.0f, -1.2f), Vec2(14.0f, 1.0f), Vec2(-14.0f, 1.0f)};
    const Polygon windowLeft{Vec2(-11.0f, -9.5f), Vec2(-6.8f, -9.5f), Vec2(-6.8f, -5.0f), Vec2(-11.0f, -5.0f)};
    const Polygon windowRight{Vec2(6.8f, -9.5f), Vec2(11.0f, -9.5f), Vec2(11.0f, -5.0f), Vec2(6.8f, -5.0f)};
    paint(node,
          {part(roof, GLYPH), part(wall, GLYPH), part(chimney, GLYPH),
           part(eave, GLYPH_DETAIL, false), part(arch(Vec2(0.0f, -16.0f), 3.8f, 11.5f), GLYPH_DETAIL, false),
           part(windowLeft, GLYPH_DETAIL, false), part(windowRight, GLYPH_DETAIL, false),
           part(icon_shapes::disc(Vec2(0.0f, 8.0f), 2.7f, 16), GLYPH_DETAIL, false)},
          Vec2(0.0f, -1.2f));
}

IconSheet::Entry glyph(const char* frame, void (*paint)(DrawNode*, const Color4F&))
{
    auto entry = piece(frame, 22, false, paint);
    entry.bake = GLYPH_BAKE;
    return entry;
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
        glyph(RESTART, restart), glyph(NEXT, next), glyph(HOME, home),
    };
}
}  // namespace panel_art

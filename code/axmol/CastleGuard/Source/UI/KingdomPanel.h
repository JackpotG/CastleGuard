#pragma once

#include "UI/PanelArt.h"
#include <algorithm>

// 所有弹窗在这里选取王城的材质和字色。页面自己决定文案、布局和命中范围。
namespace KingdomPanel
{
inline const ax::Color4B ivory(255, 240, 203, 255);
inline const ax::Color4B gold(255, 221, 150, 255);
inline const ax::Color4B pale(187, 214, 218, 255);
inline const ax::Color4B ink(80, 46, 30, 255);
inline const ax::Color4F shade(.026f, .057f, .10f, .67f);
enum class Button { Primary, Secondary, Danger, Disabled };

inline void frame(PanelArt* art, const ax::Rect& bounds)
{
    art->image("court-frame", bounds, {82, 104});
}

inline void inset(PanelArt* art, const ax::Rect& bounds)
{
    art->image("court-inset", bounds, {18, 18});
}

inline float modeCard(PanelArt* art, const ax::Rect& bounds, const char* badge)
{
    inset(art, bounds);
    const float side = std::min({148.f, bounds.size.height * .78f, bounds.size.width * .23f});
    art->image(badge, {bounds.getMinX() + 10, bounds.getMidY() - side * .5f, side, side});
    return bounds.getMinX() + side + 16;
}

inline void divider(PanelArt* art, const ax::Vec2& center, float width)
{
    art->image("court-line", {center.x - width * .5f, center.y - 13, width, 26});
}

inline void crest(PanelArt* art, const ax::Vec2& center, float scale = 1.f)
{
    const auto piece = [&](const char* key, float w, float h, float lift) {
        art->image(key, {center.x - w * scale * .5f, center.y + (lift - h * .5f) * scale, w * scale, h * scale});
    };
    piece("aura", 198, 152, 4);
    piece("wings", 234, 105, 19);
    piece("crest", 68, 76, 0);
}

inline void tab(PanelArt* art, const ax::Rect& bounds, bool selected)
{
    art->image(selected ? "court-tab" : "court-tab-idle", bounds, {24, 19});
}

inline void button(PanelArt* art, const ax::Rect& bounds, Button role = Button::Primary)
{
    const char* key = "court-primary";
    switch (role)
    {
    case Button::Primary: break;
    case Button::Secondary: key = "court-secondary"; break;
    case Button::Danger: key = "court-danger"; break;
    case Button::Disabled: key = "court-muted"; break;
    }
    art->image(key, bounds, {26, 18});
}
}

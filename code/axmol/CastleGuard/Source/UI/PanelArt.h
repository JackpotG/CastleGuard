#pragma once

#include "axmol.h"

#include <cstddef>
#include <vector>
#include <string_view>

namespace IconSheet { struct Entry; }

// Places reusable atlas pieces at the bounds calculated by the layout.
class PanelArt : public ax::Node
{
public:
    CREATE_FUNC(PanelArt);

    void clear();
    void fill(const ax::Vec2& low, const ax::Vec2& high, const ax::Color4F& color);
    void border(const ax::Vec2& low, const ax::Vec2& high, const ax::Color4F& color, float width);
    void line(const ax::Vec2& from, const ax::Vec2& to, const ax::Color4F& color, float width);
    // 使用王城图集。可指定固定边角（设计单位），其余区域由九宫格延展。
    void image(std::string_view key, const ax::Rect& bounds, ax::Size corners = {}, uint8_t opacity = 255);
    void stamp(const char* frame, const ax::Vec2& center, const ax::Color4F& color = ax::Color4F::WHITE);

    // 一块纯色方块：图集里白色贴片的不透明中心，调用方用 setScale 拉成想要的尺寸、用 setColor 与 setOpacity 上色。
    // 缺少贴片时返回 nullptr。方块的原始边长取 getTextureRect().size。
    static ax::Sprite* createSolid();

private:
    ax::Sprite* nextSprite();
    ax::Sprite* takeSprite(const char* frame, const ax::Vec2& center, const ax::Color4F& color);
    void bar(const ax::Vec2& center, const ax::Size& size, const ax::Color4F& color, float rotation = 0.0f);

    std::vector<ax::Sprite*> _sprites;
    std::size_t _used = 0;
};

namespace panel_art
{
inline constexpr char STUD[] = "panel/stud";
inline constexpr char LINK_JOINT[] = "panel/link-joint";
inline constexpr char ICON_BACK[] = "panel/icon-back";
inline constexpr char ICON_RIM[] = "panel/icon-rim";
inline constexpr float ICON_RADIUS = 25.0f;
inline constexpr char BADGE_BACK[] = "panel/badge-back";
inline constexpr char BADGE_RIM[] = "panel/badge-rim";
inline constexpr char COMPARE_ARROW[] = "panel/compare-arrow";
inline constexpr char RESTART[] = "panel/restart";
inline constexpr char NEXT[] = "panel/next";
inline constexpr char HOME[] = "panel/home";

std::vector<IconSheet::Entry> sheetEntries();
}

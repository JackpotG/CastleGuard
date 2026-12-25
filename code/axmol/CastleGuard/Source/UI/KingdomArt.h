#pragma once

#include "axmol.h"

#include <string_view>

// 城防图层的原点随美术资产提供。裁掉四周透明区域后，换帧也不会改变对接点。
namespace KingdomArt
{
const char* fontName();
ax::Label* label(ax::Node* parent, std::string_view text, float x, float y, int size,
                 ax::Color4B color = ax::Color4B(255, 240, 190, 255), int z = 2);
void fit(ax::Label* label, std::string_view text, float maxWidth);
ax::Sprite* sprite(std::string_view key);
ax::Sprite* place(ax::Node* parent, std::string_view key, float x = 0, float y = 0, int z = 0);
void frame(ax::Sprite* sprite, std::string_view key);
}  // namespace KingdomArt

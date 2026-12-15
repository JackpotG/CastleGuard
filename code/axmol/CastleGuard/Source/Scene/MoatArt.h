#pragma once

#include "UI/IconSheet.h"

namespace moat_art
{
inline constexpr float OVERSCAN = 64.0f;

enum class Layer { Bank, Lava };

std::vector<IconSheet::Entry> sheetEntries();
// bank 和 lava 使用同一套横向采样点和高度映射，宽度预览时也贴合。
void place(ax::Sprite* sprite, Layer layer, const ax::Rect& band);
}

#pragma once

#include "UI/IconSheet.h"
#include "axmol.h"

#include <vector>

namespace city_ground_art
{
inline constexpr char FRAME_FLAT[] = "terrain/city";
inline constexpr const char* FRAME_DISC = "city/disc";
inline constexpr float DISC_REFERENCE = 40.0f;  // 圆盘原稿的半径；显示时按 radius / 此值缩放

// 要摆的一个圆盘。
struct Disc
{
    ax::Vec2 center;
    float radius;
    ax::Color4F color;
};

// 主城地面上全部圆盘，按绘制顺序（先画的在下）：广场与喷泉三层、两侧树冠各 3 棵（每棵一深一浅两盘）、预留建筑位的圆点。
// viewport 是城内坐标下的可见区域。
std::vector<Disc> discs(const ax::Rect& viewport);

std::vector<IconSheet::Entry> sheetEntries();
}  // namespace city_ground_art

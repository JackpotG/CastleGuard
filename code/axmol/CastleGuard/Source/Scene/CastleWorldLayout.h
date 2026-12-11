#pragma once

#include "axmol.h"

#include <algorithm>

namespace castle_world_layout
{
constexpr float WALL_RATIO = 0.12f;
constexpr float WALL_TOTAL_RATIO = 0.18f;
constexpr float PLATFORM_DEPTH_RATIO = 0.10f;
constexpr float INNER_PARAPET_RATIO = 0.012f;
constexpr float FACE_RATIO = WALL_TOTAL_RATIO - PLATFORM_DEPTH_RATIO;  // 墙面（朝城内的立面）高度
constexpr float TOWER_WIDTH_RATIO = 0.105f;      // 角塔宽度占可见宽度的比例
constexpr float TOWER_INSET_RATIO = 0.15f;       // 角塔外缘离屏幕边的距离占可见宽度的比例
constexpr float TOWER_FOOT_DROP_RATIO = 0.025f;  // 塔脚比墙脚更靠近城内的距离占可见高度的比例

inline float platformDepth(const ax::Size& visibleSize)
{
    return visibleSize.height * PLATFORM_DEPTH_RATIO;
}

inline float faceHeight(const ax::Size& visibleSize)
{
    return visibleSize.height * FACE_RATIO;
}

inline ax::Rect cornerTowerDeck(const ax::Rect& viewport, float wallTop, bool rightSide)
{
    const float width = viewport.size.width * TOWER_WIDTH_RATIO;
    const float inset = viewport.size.width * TOWER_INSET_RATIO;
    const float left = rightSide ? viewport.getMaxX() - inset - width : viewport.getMinX() + inset;
    const float depth = platformDepth(viewport.size);
    return ax::Rect(left, wallTop - depth, width, depth);
}

inline float obliqueWallTop(const ax::Size& visibleSize)
{
    return visibleSize.height * WALL_TOTAL_RATIO;
}

inline float cityPanDistance(const ax::Size& visibleSize)
{
    return visibleSize.height - obliqueWallTop(visibleSize);
}

inline float cityWallBase(const ax::Size& visibleSize)
{
    return visibleSize.height * (1.0f - WALL_TOTAL_RATIO);
}

inline float battleWallBase(const ax::Size& visibleSize)
{
    return cityWallBase(visibleSize) - cityPanDistance(visibleSize);
}
}  // namespace castle_world_layout

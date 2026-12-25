#pragma once

#include "axmol.h"

#include <algorithm>

// 主城（闯关主页）的摆放：建筑和“未来建筑位”在城内地面上的位置与大小，都是可见区域的比例，
// 并设有像素上限（大屏不会无限放大）。纯几何，不依赖显示，主城地面与建筑视图共用这一份。
// viewport 是城内坐标下的可见区域；城内坐标与战场的关系见 castle_world_layout。
namespace city_layout
{
// 城堡工坊：左上方的大建筑
inline ax::Size workshopSize(const ax::Size& visible)
{
    return {std::min(visible.width * 0.22f, 165.0f), std::min(visible.height * 0.125f, 160.0f)};
}

inline ax::Rect workshopBounds(const ax::Rect& viewport)
{
    const auto size = workshopSize(viewport.size);
    return {viewport.getMinX() + viewport.size.width * 0.23f - size.width * 0.5f,
            viewport.getMinY() + viewport.size.height * 0.67f - size.height * 0.5f, size.width, size.height};
}

// 钟楼与工坊分列城门大道两侧，基线和文字区对齐。
inline ax::Rect oathTowerBounds(const ax::Rect& viewport)
{
    auto bounds = workshopBounds(viewport);
    bounds.origin.x = viewport.getMaxX() - (bounds.getMaxX() - viewport.getMinX());
    return bounds;
}

// 民居与商铺：城门前广场两侧的小房子
inline ax::Size houseSize(const ax::Size& visible)
{
    return {std::min(visible.width * 0.11f, 80.0f), std::min(visible.height * 0.055f, 70.0f)};
}

inline ax::Rect houseBounds(const ax::Rect& viewport, bool rightSide)
{
    const auto size = houseSize(viewport.size);
    const float centerX = viewport.getMinX() + viewport.size.width * (rightSide ? 0.77f : 0.23f);
    return {centerX - size.width * 0.5f, viewport.getMinY() + viewport.size.height * 0.10f - size.height * 0.5f,
            size.width, size.height};
}

inline ax::Rect cottageBounds(const ax::Rect& viewport) { return houseBounds(viewport, false); }
inline ax::Rect townShopBounds(const ax::Rect& viewport) { return houseBounds(viewport, true); }

// 右侧预留的“未来建筑位”：一个浅色边框加中心的小圆点，提示这里以后会盖新建筑。
inline ax::Vec2 futurePlotCenter(const ax::Rect& viewport)
{
    return {viewport.getMinX() + viewport.size.width * 0.77f, viewport.getMinY() + viewport.size.height * 0.29f};
}

// 边框的半宽半高（比工坊的占地稍大一圈）。
inline ax::Size futurePlotHalfSize(const ax::Size& visible)
{
    const auto size = workshopSize(visible);
    return {size.width * 0.55f, size.height * 0.55f};
}
}  // namespace city_layout

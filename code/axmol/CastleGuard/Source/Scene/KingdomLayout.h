#pragma once

#include "Scene/WallFacilitySlots.h"

// 王城和战场共用城墙的同一条上沿。图稿 y 向下，游戏坐标 y 向上。
namespace kingdom_layout
{
constexpr float width = 720, height = 1280, depth = 230;
constexpr float pivotDepth = 74;
// 王城局部坐标向城内为负。关卡匾挂在城门上方，下沿保留车队出入的门洞。
inline constexpr ax::Vec2 stagePlaque{width * .5f, -169};
inline std::array<ax::Rect, 2> cityWallets()
{
    return {ax::Rect(width * .5f - 176, -1239, 152, 42),
            ax::Rect(width * .5f + 24, -1239, 152, 42)};
}

inline float wallScale(const ax::Size& size)
{
    return std::min(size.width / width, castle_world_layout::obliqueWallTop(size) / depth);
}

inline ax::Vec2 onWall(const ax::Rect& viewport, float top, float x, float y)
{
    return {viewport.getMinX() + x * viewport.size.width / width,
            top - y * castle_world_layout::obliqueWallTop(viewport.size) / depth};
}

inline ax::Vec2 bowPivot(const ax::Rect& viewport, float top)
{
    return onWall(viewport, top, width * .5f, pivotDepth);
}

inline ax::Vec2 facilityAnchor(wall_facility::Slot slot, const ax::Rect& viewport, float top)
{
    using wall_facility::Slot;
    switch (slot)
    {
    case Slot::TowerLeft: return onWall(viewport, top, 128, 80);
    case Slot::TowerRight: return onWall(viewport, top, 592, 80);
    case Slot::WalkLeft: return onWall(viewport, top, 215, 104);
    case Slot::WalkRight: return onWall(viewport, top, 505, 104);
    case Slot::ParapetLeft: return onWall(viewport, top, 40, 88);
    case Slot::ParapetRight: return onWall(viewport, top, 680, 88);
    }
    return {};
}

// 战场城墙两翼显示战利品，城门正中留给接防消息。飞金币也以这里的图标为终点。
inline std::array<ax::Rect, 2> wallets(const ax::Rect& viewport)
{
    const float scale = std::min(viewport.size.width / width, viewport.size.height / height);
    const float y = viewport.getMinY() + castle_world_layout::obliqueWallTop(viewport.size) * (40.f / depth);
    return {ax::Rect(viewport.getMinX() + 23 * scale, y - 21 * scale, 148 * scale, 42 * scale),
            ax::Rect(viewport.getMaxX() - 171 * scale, y - 21 * scale, 148 * scale, 42 * scale)};
}

inline ax::Rect dispatch(const ax::Rect& viewport)
{
    const auto slots = wallets(viewport);
    const float scale = wallScale(viewport.size);
    return {viewport.getMidX() - 123 * scale, slots[0].getMidY() - 32 * scale, 246 * scale, 64 * scale};
}
}  // namespace kingdom_layout

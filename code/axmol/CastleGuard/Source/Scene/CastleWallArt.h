#pragma once

#include "Scene/CastleWorldLayout.h"
#include "UI/IconSheet.h"
#include "axmol.h"

#include <algorithm>
#include <vector>

// 城墙的美术：墙面、步道、墙垛、角塔、门楼、城门、铭牌、弓座。
// 矢量原稿是唯一图形来源：开发版导出器把它们烘焙进图集，运行时由 CastleWallView 以精灵拼出整座城墙。
// 原稿都按 720×1280 的参考尺寸以“名义矩形”的中心为原点书写；运行时按实际可见尺寸缩放：
//   - 墙面、步道、墙垛是可以横向重复的砖带，每块宽 TILE_WIDTH（两侧多画 2 个单位互相重叠，不露缝），
//     实际块数 tileCount(w)，块宽在 TILE_WIDTH 上下略微拉伸以恰好铺满；
//   - 角塔、城门、门楼随宽高比例缩放，与旧版 DrawNode 城墙的几何一一对应。
namespace castle_wall_art
{
inline constexpr const char* FRAME_FACE = "wall/face";
inline constexpr const char* FRAME_WALK = "wall/walk";
inline constexpr const char* FRAME_MERLON_OUTER = "wall/merlon-outer";
inline constexpr const char* FRAME_MERLON_INNER = "wall/merlon-inner";
inline constexpr const char* FRAME_BARBICAN_HALF = "wall/barbican-half";  // 右半，左半用镜像
inline constexpr const char* FRAME_TOWER_FACE = "wall/tower-face";
inline constexpr const char* FRAME_TOWER_DECK = "wall/tower-deck";
inline constexpr const char* FRAME_GATE_HALF = "wall/gate-half";          // 右半，左半用镜像
inline constexpr const char* FRAME_PLAQUE = "wall/plaque";
inline constexpr const char* FRAME_BOW_STATION = "wall/bow-station";

inline constexpr float REF_WIDTH = 720.0f;
inline constexpr float REF_HEIGHT = 1280.0f;
inline constexpr float TILE_WIDTH = 120.0f;  // 砖带每块的名义宽度，也是砖缝图案的周期
inline constexpr float TILE_OVERLAP = 2.0f;  // 每块两侧多画的重叠量
inline constexpr float SEAM_OVERLAP = 2.0f;  // 镜像对称的部件，右半向左多画的重叠量，两半在中线处互相盖住

// 名义尺寸（参考分辨率下，与 castle_world_layout 的比例同源）。
inline constexpr float FACE_HEIGHT = REF_HEIGHT * castle_world_layout::FACE_RATIO;
inline constexpr float WALK_HEIGHT = REF_HEIGHT * castle_world_layout::PLATFORM_DEPTH_RATIO;
inline constexpr float TOWER_WIDTH = REF_WIDTH * castle_world_layout::TOWER_WIDTH_RATIO;
inline constexpr float TOWER_FACE_HEIGHT =
    REF_HEIGHT * (castle_world_layout::FACE_RATIO + castle_world_layout::TOWER_FOOT_DROP_RATIO);
inline constexpr float GATE_OPENING_WIDTH = REF_WIDTH * 0.17f;
inline constexpr float BARBICAN_WIDTH = REF_WIDTH * 0.32f;
inline constexpr float MERLON_OUTER_HEIGHT = 20.0f;
inline constexpr float MERLON_INNER_HEIGHT = 30.0f;
inline constexpr float BARBICAN_BELOW_FACE_TOP = 26.0f;   // 门楼压进墙面顶端以下的高度
inline constexpr float BARBICAN_ABOVE_FACE_TOP = 36.0f;   // 含垛口，门楼高出墙面顶端的高度
inline constexpr float PLAQUE_WIDTH = 64.0f;
inline constexpr float PLAQUE_HEIGHT = 40.0f;
inline constexpr float TORCH_OFFSET_X = 82.0f;            // 城门两侧火把离门中线的距离
inline constexpr float TORCH_HEIGHT_ABOVE_BASE = 42.0f;   // 火把杯口离墙脚的高度
inline constexpr float TORCH_HALF_WIDTH = 12.0f;          // 火把托架与火焰的半宽
inline constexpr float PLAQUE_TORCH_GAP = 6.0f;           // 铭牌与火把之间留的空隙

// 铭牌的缩放：宽度取屏宽的 8.6%、高度取屏高的 3.2% 两者中较小的比例，最大 1 倍。
inline float plaqueScale(float width, float height)
{
    return std::min({1.0f, width * 0.086f / PLAQUE_WIDTH, height * 0.032f / PLAQUE_HEIGHT});
}

// 铭牌中心在城门中线左侧多远：挂在左边火把的外侧，不压住火把。
inline float plaqueOffsetX(float width, float height)
{
    const float unit = width / REF_WIDTH;
    return (TORCH_OFFSET_X + TORCH_HALF_WIDTH + PLAQUE_TORCH_GAP) * unit + PLAQUE_WIDTH * plaqueScale(width, height) * 0.5f;
}

// 铺满宽度 width 需要的砖带块数，以及每块的实际宽度。
int tileCount(float width);
inline float tileWidth(float width) { return width / static_cast<float>(tileCount(width)); }

// 弓座（弓下的石台）。名义原点在台座底边中心，参考尺寸见 .cpp。
inline constexpr float BOW_STATION_HALF_WIDTH = 43.0f;

std::vector<IconSheet::Entry> sheetEntries();
}  // namespace castle_wall_art

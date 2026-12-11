#pragma once

#include "UI/IconSheet.h"
#include "axmol.h"

#include <vector>

// 熔岩带的美术：矢量原稿是唯一图形来源，开发版导出器把它们烘焙进图集的“战场页”，
// 运行时由 UI/LavaView 摆放精灵；图集缺失时 IconView 退回这里的矢量绘制。
// 动画规则在 Scene/LavaFlow，这里只有“长什么样”。
namespace lava_art
{
// 流纹：亮黄色的细长光带（三种长短和弯法），名义长度 150 / 100 / 124。
inline constexpr const char* FRAME_FLOW[3] = {"lava/flow-a", "lava/flow-b", "lava/flow-c"};
// 浮渣：暗红色的硬壳碎块，边缘透出岩浆的亮光，名义宽度约 52 / 68 / 36。
inline constexpr const char* FRAME_CRUST[3] = {"lava/crust-a", "lava/crust-b", "lava/crust-c"};
// 岸石：熔岩带外沿的玄武岩，朝岩浆的一侧有暖光。
inline constexpr const char* FRAME_ROCK[3] = {"lava/rock-a", "lava/rock-b", "lava/rock-c"};
inline constexpr const char* FRAME_BUBBLE = "lava/bubble";  // 气泡，半径约 10
inline constexpr const char* FRAME_POP = "lava/pop";        // 气泡破裂：圆环加四溅的火滴
inline constexpr const char* FRAME_EMBER = "lava/ember";    // 火星
inline constexpr const char* FRAME_FLAME = "lava/flame";    // 岸边的火舌：与城墙火盆同一份原稿，登记在战场页以便合批
inline constexpr const char* FRAME_GLOW = "lava/glow";      // 白色柔光圆，运行时着色，用来烘托岩浆的热光
inline constexpr float GLOW_REFERENCE = 48.0f;

// 岩浆面（静态）：暗色岩壳、竖向渐变的岩浆、横向略有明暗。原点在熔岩带左下角。
// 它是一个 DrawNode 里的一小组渐变四边形，不随时间变化，不占每帧开销。
void drawBody(ax::DrawNode* node, float width, float height);

// 登记进图集的熔岩帧。IconSheet 在构建登记表时调用。
std::vector<IconSheet::Entry> sheetEntries();
}  // namespace lava_art

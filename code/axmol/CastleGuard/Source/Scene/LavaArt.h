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
// 碎岩：前沿外零星散落的冷却玄武岩，朝岩浆的一侧有暖光。
inline constexpr const char* FRAME_ROCK[3] = {"lava/rock-a", "lava/rock-b", "lava/rock-c"};
inline constexpr const char* FRAME_BUBBLE = "lava/bubble";  // 气泡，半径约 10
inline constexpr const char* FRAME_POP = "lava/pop";        // 气泡破裂：圆环加四溅的火滴
inline constexpr const char* FRAME_EMBER = "lava/ember";    // 火星
inline constexpr const char* FRAME_FLAME = "lava/flame";    // 火舌：与城墙火盆同一份原稿，登记在战场页。熔岩前沿现在不放火舌（看上去像插在地上），帧保留登记以便复用
inline constexpr const char* FRAME_GLOW = "lava/glow";      // 白色柔光圆，运行时着色，用来烘托岩浆的热光
inline constexpr float GLOW_REFERENCE = 48.0f;
inline constexpr float EDGE_STEP = 16.0f;  // 岸线烘焙与贴图变形共用分段步长

// 熔岩池和战场地面是持平的：它是地面上裂开的一道口子，岩浆从裂缝里涌出来、向外淌，没有高出地面的岸壁
// （怪物走过时脚下就是地面，不会像站在一堵墙前面）。远处的一边是凹凸不齐的熔岩前沿，一道暗色的冷却壳，
// 再往外是从前沿伸进地面的发光裂缝；近墙的一边藏在城墙脚下。
//
// 带的名义高度 height 就是熔岩宽度（伤害范围）。远边的前沿在名义高度上下起伏，
// 起伏范围是 [height - edgeDip, height + edgeBulge]：往里凹进的最大深度与往外淌出的最大长度。
float edgeDip(float bandHeight);
float edgeBulge(float bandHeight);
// 前沿在横向位置 x 的高度（相对带的左下角）。连续、有界、同样的输入总是同样的输出。
float edgeHeight(float x, float bandHeight);
// 动画元素（流纹、浮渣、气泡）可以活动的高度：前沿凹得最深处以下，这样它们永远不会跑到熔岩之外。
float flowHeight(float bandHeight);

// 岩浆面与前沿（静态）：竖向渐变的岩浆、横向略有明暗，前沿一圈发亮的熔融边。
// 岸线以外的部分（冷却壳、焦黑、渗进地里的裂缝）是河岸，画在战场背景里，见 Scene/MoatBankArt.h；两边共用上面的 edgeHeight。
// 一个 DrawNode 里的渐变四边形和线段，不随时间变化，不占每帧开销。原点在熔岩带左下角。
void drawBody(ax::DrawNode* node, const ax::Rect& band);

// 登记进图集的熔岩帧。IconSheet 在构建登记表时调用。
std::vector<IconSheet::Entry> sheetEntries();
}  // namespace lava_art

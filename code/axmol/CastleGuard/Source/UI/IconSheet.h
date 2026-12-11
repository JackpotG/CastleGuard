#pragma once

#include "axmol.h"

#include <functional>
#include <string>
#include <vector>

// 图标图集：登记全部图标的矢量原稿，并负责载入烘焙结果 Content/atlas/ui-icons.{png,plist}。
// 流程：矢量绘制函数 →（开发版导出器 IconSheetExporter 烘焙）→ PNG + plist → 运行时 IconView 显示精灵。
// 矢量绘制是唯一的图形来源，位图不手改；改了绘制代码或 progression-icons.json 后要重新导出。
namespace IconSheet
{
inline constexpr const char* PLIST = "atlas/ui-icons.plist";
// 烘焙分辨率是设计单位的倍数；显示时精灵缩小回 1/BAKE_SCALE。
inline constexpr float BAKE_SCALE = 2.0f;

struct Entry
{
    std::string frame;   // 稳定帧名，见 IconFrames
    float half = 0;      // 图标位于 [-half, half]² 内（设计单位，含线宽），决定烘焙格大小
    float reference = 1; // draw 按此半径绘制；IconView 按 radius / reference 缩放
    bool tinted = false; // true：烘焙成白色，显示时用颜色着色
    // 在图标中心为原点的 DrawNode 上绘制矢量原稿。tinted 的帧用 tint 作色，其余忽略它。
    std::function<void(ax::DrawNode*, const ax::Color4F& tint)> draw;
};

// 全部图标，顺序固定；导出器、测试和显示共用这一份登记。
const std::vector<Entry>& entries();
const Entry* find(const std::string& frame);

// 首次调用时载入图集并为纹理生成 mipmap；图集缺失或损坏返回 false（已记日志）。
bool load();
}  // namespace IconSheet

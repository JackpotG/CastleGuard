#pragma once

#include "axmol.h"

// 开发期实验（docs/16）：把程序化 DrawNode 图形烘焙成图集，对比外观、弓的发射动画和绘制调用。
// 只有 CMake 选项 CG_ATLAS_EXPERIMENT=ON 时才编译实现并替换游戏入口；默认关闭，对游戏没有影响。
namespace AtlasBakeExperiment
{
ax::Scene* createScene();
}

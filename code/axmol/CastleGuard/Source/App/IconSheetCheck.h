#pragma once

#include "axmol.h"

// 开发工具：检查已提交的图标图集是否仍与矢量原稿一致。
// 环境变量 CG_CHECK_UI_ICONS 非空时，启动场景换成检查场景：在内存里按导出的同一流水线重新烘焙，
// 与 Content/atlas 里已提交的图集比较布局和像素，打印差别最大的几个，并以退出码表示结果
// （0 一致，1 不一致）。没有该变量时游戏照常启动。
// 改了矢量绘制代码或 progression-icons.json 后运行它，不一致就重新导出，见 docs/17。
namespace IconSheetCheck
{
ax::Scene* createSceneIfRequested();
}

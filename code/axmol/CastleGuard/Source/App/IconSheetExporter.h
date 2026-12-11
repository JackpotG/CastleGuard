#pragma once

#include "axmol.h"

// 开发工具：把 IconSheet 登记的全部矢量图标烘焙成图集 PNG + plist。
// 只在桌面开发时使用：环境变量 CG_EXPORT_UI_ICONS 指向输出目录时，启动场景换成导出场景，
// 烘焙并写出文件后退出；没有该变量时游戏照常启动。流程与命令见 docs/17。
namespace IconSheetExporter
{
// 需要导出时返回导出场景，否则返回 nullptr。
ax::Scene* createSceneIfRequested();
}

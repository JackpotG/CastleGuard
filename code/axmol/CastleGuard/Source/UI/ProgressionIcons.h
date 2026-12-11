#pragma once

#include "axmol.h"
#include <string>
#include <vector>

// 与配置工具共用 Content/config/progression-icons.json 的矢量图形。
// 这里的矢量绘制是图标的唯一图形来源；游戏运行时显示的是它烘焙出的图集精灵（见 IconSheet）。
namespace ProgressionIcons
{
void draw(ax::DrawNode* art, const std::string& icon, const std::string& key,
          const std::string& attribute, float radius, float opacity = 1);

// 按 draw 的同一顺序解析稳定图标 id：icon 的 id → key 的 id 或别名 → attribute 的 id 或别名 → generic。
// 目录不可用或没有 generic 时返回空串。
std::string resolve(const std::string& icon, const std::string& key, const std::string& attribute);

// 目录里全部图标的稳定 id，按文件顺序。
std::vector<std::string> ids();

// 图标目录内容的哈希（忽略换行差异），导出图集时写入，用来发现目录改了但图集没重导。
std::string catalogHash();
}

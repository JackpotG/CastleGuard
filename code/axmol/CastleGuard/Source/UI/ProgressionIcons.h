#pragma once

#include "axmol.h"
#include <string>

// 与配置工具共用 Content/config/progression-icons.json 的矢量图形。
namespace ProgressionIcons
{
void draw(ax::DrawNode* art, const std::string& icon, const std::string& key,
          const std::string& attribute, float radius, float opacity = 1);
}

#pragma once

#include "axmol.h"

#include <vector>

// 精细矢量图标的几何：圆弧带、圆角矩形、拱形、圆，全部是凸多边形（DrawNode 按扇形剖分，凹的会画错）。
// 这里只产出点，不依赖显示环境，所以能直接做单元测试；图标原稿用 paint 把它们画进 DrawNode。
// 图标在 2 至 4 倍分辨率烘焙，再缩小显示，所以弧线只需要分得够细，不必做任何边缘柔化。
namespace icon_shapes
{
using Polygon = std::vector<ax::Vec2>;

// 极坐标取点：center 为圆心，degrees 逆时针为正，0 度指向 +x。
ax::Vec2 polar(const ax::Vec2& center, float radius, float degrees);

// 圆弧带：沿半径 radius 的圆画宽 thickness 的带，从 fromDegrees 扫到 toDegrees（to 小于 from 就是顺时针）。
// 每一小段是一个凸四边形；roundStart / roundEnd 在对应一端接一个半圆，端头是圆的。
std::vector<Polygon> arcBand(const ax::Vec2& center, float radius, float thickness, float fromDegrees,
                             float toDegrees, bool roundStart = false, bool roundEnd = false,
                             float stepDegrees = 6.0f);

// 圆角矩形：一个凸多边形。corners 是要做成圆角的角（CORNER_* 按位或），其余的角保持直角。
inline constexpr int CORNER_BOTTOM_LEFT = 1;
inline constexpr int CORNER_BOTTOM_RIGHT = 2;
inline constexpr int CORNER_TOP_RIGHT = 4;
inline constexpr int CORNER_TOP_LEFT = 8;
inline constexpr int CORNER_ALL = 15;
Polygon roundedRect(const ax::Vec2& low, const ax::Vec2& high, float radius, int corners = CORNER_ALL,
                    int cornerSegments = 6);

// 拱形（门洞）：底边中点 bottomCenter，半宽 halfWidth，总高 height，顶部是半圆。
Polygon arch(const ax::Vec2& bottomCenter, float halfWidth, float height, int segments = 10);

Polygon disc(const ax::Vec2& center, float radius, int sides = 24);

// 一个着色部件：若干块凸多边形，同一种颜色。castsShadow 为真的部件在 paint 时先投一层影子。
struct Part
{
    std::vector<Polygon> polygons;
    ax::Color4F color;
    bool castsShadow = true;
};

Part part(const Polygon& polygon, const ax::Color4F& color, bool castsShadow = true);
Part part(std::vector<Polygon> polygons, const ax::Color4F& color, bool castsShadow = true);

// 先把所有投影部件整体平移 shadowOffset、用 shadowColor 画一层影子，再按顺序画各部件；
// offset 整体平移图标（居中用）。影子是半透明的，所以投影部件之间不要重叠，否则重叠处影子会更深。
void paint(ax::DrawNode* node, const std::vector<Part>& parts, const ax::Vec2& offset = ax::Vec2::ZERO,
           const ax::Vec2& shadowOffset = ax::Vec2(0.0f, -1.5f),
           const ax::Color4F& shadowColor = ax::Color4F(0.0f, 0.0f, 0.0f, 0.28f));

// 单块多边形，不带影子。
void fill(ax::DrawNode* node, const Polygon& polygon, const ax::Color4F& color,
          const ax::Vec2& offset = ax::Vec2::ZERO);
}  // namespace icon_shapes

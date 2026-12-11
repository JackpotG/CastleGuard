#pragma once

#include "axmol.h"

#include <initializer_list>

// 矢量原稿的画笔：在 DrawNode 上作画，所有坐标先平移一个固定偏移。
// 图集每一格以图形包围盒的中心为原点，而原稿习惯用“部件自己的名义中心或脚底”作原点，
// 画笔负责把两者对上，原稿本身保持用自然坐标书写。
class ArtPen
{
public:
    ArtPen(ax::DrawNode* node, const ax::Vec2& offset) : _node(node), _offset(offset) {}

    ax::Vec2 at(float x, float y) const { return ax::Vec2(x, y) + _offset; }

    void rect(float x0, float y0, float x1, float y1, const ax::Color4F& color) const
    {
        _node->drawSolidRect(at(x0, y0), at(x1, y1), color);
    }
    void outline(float x0, float y0, float x1, float y1, const ax::Color4F& color, float width) const
    {
        _node->drawRect(at(x0, y0), at(x1, y1), color, width);
    }
    void line(float x0, float y0, float x1, float y1, const ax::Color4F& color, float width) const
    {
        _node->drawLine(at(x0, y0), at(x1, y1), color, width);
    }
    void circle(float x, float y, float radius, const ax::Color4F& color, int segments = 16) const
    {
        _node->drawSolidCircle(at(x, y), radius, 0.0f, segments, color);
    }
    void poly(std::initializer_list<ax::Vec2> points, const ax::Color4F& color) const
    {
        ax::Vec2 shifted[16];
        int count = 0;
        for (const auto& point : points)
            if (count < 16) shifted[count++] = point + _offset;
        _node->drawSolidPoly(shifted, count, color);
    }
    void polyLine(std::initializer_list<ax::Vec2> points, bool closed, const ax::Color4F& color, float width) const
    {
        ax::Vec2 shifted[16];
        int count = 0;
        for (const auto& point : points)
            if (count < 16) shifted[count++] = point + _offset;
        _node->drawPoly(shifted, count, closed, color, width);
    }

private:
    ax::DrawNode* _node;
    ax::Vec2 _offset;
};

// 把一个以名义中心为原点的部件登记成图集帧：content 是图形的包围盒（相对名义中心）。
// 格子以包围盒中心为中心，pivot 把名义中心放回节点原点，所以显示时仍以名义中心摆放。
inline ax::Vec2 artCenter(const ax::Rect& content)
{
    return ax::Vec2(content.getMidX(), content.getMidY());
}

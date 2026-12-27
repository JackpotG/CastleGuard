#pragma once

#include "UI/BowPart.h"
#include <array>

// 战斗层的只读状态字，无触摸监听。文字随控制权即时切换，饰线单独展开。
class BowCaption
{
public:
    void init(ax::Node* battle);
    void layout(ax::Vec2 pivot, float scale);
    ax::Node* createFlightLayer(ax::Node* projectiles);
    ax::Rect textBounds() const;
    void update(bool visible, bool automatic, float elapsed);

private:
    ax::Node* _root = nullptr;
    BowPart _title[2];
    ax::DrawNode *_lines = nullptr, *_mask = nullptr;
    std::array<BowPart, 2> _shade, _glint;
    float _enter = -1;
};

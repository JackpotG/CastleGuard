#pragma once

#include "UI/BowPart.h"
#include <array>

// 弓身上方的只读状态字，无触摸监听。文字随控制权即时切换，饰线单独展开。
class BowCaption
{
public:
    void init(ax::Node* world, int z);
    void layout(ax::Vec2 pivot, float scale);
    ax::Node* createFlightLayer(ax::Node* projectiles);
    ax::Rect textBounds() const;
    void announce() { _time = {}; }
    void update(float dt, bool visible, bool automatic);

private:
    ax::Node* _root = nullptr;
    BowPart _title[2];
    ax::DrawNode *_lines = nullptr, *_mask = nullptr;
    std::array<BowPart, 2> _shade, _glint;
    bow_motion::CaptionTime _time;
    float _enter = -1;
};

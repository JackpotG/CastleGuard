#pragma once

#include "axmol.h"

// 飞箭节点的局部 +X 指向箭尖。尾光沿实际飞行距离从箭尾逐渐拉长，随箭一起回池。
class ArrowTrail
{
public:
    void launch(ax::Node* arrow, int count, float interval);
    void travel(const ax::Vec2& displacement);
    void hide();

private:
    ax::Sprite* _light = nullptr;
    float _length = 0.f;
    float _target = 0.f;
};

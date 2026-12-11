#pragma once

#include "axmol.h"

class IconView;

// 一簇会摇曳的火焰：火盆和城门火把共用。节点原点是火焰底部中心，向上燃烧。
// 画面是图集里的一帧精灵，摇曳靠节点缩放和透明度的循环动作实现（几十个字节的开销，没有逐帧顶点计算）。
class FlameView : public ax::Node
{
public:
    // frame 默认是城墙火盆的火焰；熔岩带用自己图集页里的同款火焰，这样和熔岩的其他精灵能连着合批。
    static FlameView* create(const char* frame = nullptr);

    // 火焰整体的大小倍数（1 是设计尺寸）。摇曳在它的基础上进行。
    void setFlameScale(float scale);

private:
    bool init(const char* frame);

    IconView* _flame = nullptr;
};

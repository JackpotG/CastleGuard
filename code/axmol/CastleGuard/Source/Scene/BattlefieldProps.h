#pragma once

#include "axmol.h"

// 战场地面上的树、石头、草丛：一组图集精灵，随战场布局一起重建。
// 地面本体（底色、草地、道路、栅栏）仍是 DrawNode；这里只负责装饰，所以装饰多了也不增加顶点数。
class BattlefieldProps : public ax::Node
{
public:
    static BattlefieldProps* create();

    // 按战场矩形摆出全部装饰；重复调用会先清掉旧的。
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize, float wallTop);
};

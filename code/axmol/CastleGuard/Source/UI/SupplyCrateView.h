#pragma once

#include "Scene/WallSupplyArt.h"
#include "axmol.h"

class IconView;

// 城墙边的补给箱（金币箱、水晶箱）：一张图集精灵，拉伸到给定矩形。
// 可独立创建和摆放；矩形不变时 layout 什么也不做。
class SupplyCrateView : public ax::Node
{
public:
    static SupplyCrateView* create(wall_supply_art::Kind kind);

    // bounds 是箱子的外框矩形（与矢量版 drawOpenCrate 的 bounds 同义）。
    void layout(const ax::Rect& bounds);

private:
    bool init(wall_supply_art::Kind kind);

    IconView* _icon = nullptr;
    ax::Rect _bounds;
};

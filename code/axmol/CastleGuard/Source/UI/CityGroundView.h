#pragma once

#include "axmol.h"

class IconView;
class PanelArt;

// 主城的地面：底色、道路、城墙内侧的石带、广场、喷泉、树和预留建筑位。可独立创建和布局。
// 地面底图和各个圆盘由图集提供。
// 布局用城内坐标：可见区域加上城墙脚的位置（城墙本身由 CastleWallView 负责）。
class CityGroundView : public ax::Node
{
public:
    static CityGroundView* create();

    void layout(const ax::Rect& viewport);

private:
    bool init() override;

    IconView* _flat = nullptr;     // 地面底图
    PanelArt* _plot = nullptr;
    ax::Node* _discs = nullptr;     // 圆盘精灵，每次布局重建
};

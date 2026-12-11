#pragma once

#include "UI/CityBuildingArt.h"
#include "axmol.h"
#include "ui/CocosGUI.h"

class IconView;

// 可独立挂到任意场景的建筑视图。旧建筑保留原轮廓、配色和文字样式。
// 登记了图集帧的建筑（工坊、民居、商铺）以精灵显示，按占地矩形做横纵缩放；
// 没有登记的建筑（军械所、研究院、城防营）仍用矢量绘制，两种路径对外完全一样。
class CityBuildingView : public ax::Node
{
public:
    using Kind = city_building_art::Kind;
    static CityBuildingView* create(Kind kind);
    bool initWithKind(Kind kind);
    void layout(const ax::Rect& bounds);
    bool containsWorldPoint(const ax::Vec2& point) const;

private:
    void layoutSprites(const ax::Size& size);
    void layoutVector(const ax::Rect& local);

    Kind _kind = Kind::Armory;
    IconView* _sprite = nullptr;      // 建筑本体
    IconView* _signSprite = nullptr;  // 本体之上的另一层（工坊的盾旗）
    ax::DrawNode* _art = nullptr;     // 矢量路径，仅没有图集帧的建筑才创建
    ax::ui::Text* _title = nullptr;
    ax::ui::Text* _detail = nullptr;
};

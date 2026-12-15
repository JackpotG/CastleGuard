#pragma once

#include "UI/CityBuildingArt.h"
#include "axmol.h"
#include "ui/CocosGUI.h"

class IconView;

// 可独立挂到任意场景的建筑视图。旧建筑保留原轮廓、配色和文字样式。
// 图集精灵随占地矩形横纵缩放。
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

    Kind _kind = Kind::Armory;
    IconView* _sprite = nullptr;      // 建筑本体
    IconView* _signSprite = nullptr;  // 本体之上的另一层（工坊的盾旗）
    ax::ui::Text* _title = nullptr;
    ax::ui::Text* _detail = nullptr;
};

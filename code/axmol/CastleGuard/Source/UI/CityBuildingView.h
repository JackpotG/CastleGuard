#pragma once

#include "axmol.h"
#include "ui/CocosGUI.h"

// 可独立挂到任意场景的建筑视图。旧建筑保留原轮廓、配色和文字样式。
class CityBuildingView : public ax::Node
{
public:
    enum class Kind { Armory, Academy, Wallworks, Cottage, TownShop, Workshop };
    static CityBuildingView* create(Kind kind);
    bool initWithKind(Kind kind);
    void layout(const ax::Rect& bounds);
    bool containsWorldPoint(const ax::Vec2& point) const;

private:
    Kind _kind = Kind::Armory;
    ax::DrawNode* _art = nullptr;
    ax::DrawNode* _foregroundArt = nullptr;
    ax::ui::Text* _title = nullptr;
    ax::ui::Text* _detail = nullptr;
};

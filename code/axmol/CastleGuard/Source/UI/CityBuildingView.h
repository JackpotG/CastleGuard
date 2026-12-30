#pragma once

#include "UI/CityBuildingArt.h"
#include "UI/SceneryWind.h"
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
    enum class Illustration { Original, Courtyard };
    static CityBuildingView* createIllustrated(Kind kind, Illustration style = Illustration::Original,
                                               ax::Node* streetSigns = nullptr);
    void samplePennant(float elapsed) const { _wind.sample(elapsed); }
    void swingBell(float rotation);
    bool initWithKind(Kind kind);
    void layout(const ax::Rect& bounds);
    bool containsWorldPoint(const ax::Vec2& point) const;

private:
    void layoutSprites(const ax::Size& size);

    SceneryWind _wind;
    Kind _kind = Kind::Armory;
    ax::Node* _illustration = nullptr;
    ax::Node* _streetSign = nullptr;  // 与建筑同坐标系的街牌前景，也可随独立建筑一起使用
    ax::Sprite* _bell = nullptr;
    IconView* _sprite = nullptr;      // 建筑本体
    IconView* _signSprite = nullptr;  // 本体之上的另一层（工坊的盾旗）
    ax::ui::Text* _title = nullptr;
    ax::ui::Text* _detail = nullptr;
};

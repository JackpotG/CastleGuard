#pragma once

#include "Battle/CastleDefenseModel.h"
#include "axmol.h"

#include <vector>

class IconView;
class LavaView;
class WallFacilityView;

// 城防的画面：魔法塔（放在城墙设施挂点上）、岩浆带和魔法弹。城防的数值与规则在 CastleDefenseModel。
class CastleDefenseView
{
public:
    // facilities：城墙设施视图，魔法塔作为设施放进它的塔台挂点；视图由调用方创建和布局，先于本类的 layout。
    void init(ax::Node* battleRoot, WallFacilityView* facilities);
    void layout(const ax::Rect& field, const ax::Vec2& wall);
    void setFacilities(int towers, float lavaWidth);
    void drawProjectiles(const std::vector<MagicBolt>& bolts);
    void clearProjectiles();
    SpellPoint towerMuzzle(int index) const;
private:
    void placeTowers();
    void placeLava();
    WallFacilityView* _facilities = nullptr;
    LavaView* _lava = nullptr;  // 岩浆带：动画由它自己驱动，这里只管摆在哪、多宽
    // 魔法弹：图集精灵池，每帧只更新位置和朝向，用不到的隐藏。
    ax::Node* _bolts = nullptr;
    std::vector<IconView*> _boltPool;
    ax::Rect _field;
    ax::Vec2 _wall;
    int _towerCount = 0;
    float _lavaWidth = 0;
};

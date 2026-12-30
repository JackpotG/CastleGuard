#pragma once

#include "Battle/CastleDefenseModel.h"
#include "UI/EffectLayers.h"
#include "axmol.h"

#include <functional>
#include <vector>

class IconView;
class LavaView;
class WallFacilityView;

// 城防的画面：魔法塔（放在城墙设施挂点上）、岩浆带和魔法弹。城防的数值与规则在 CastleDefenseModel。
class CastleDefenseView
{
public:
    // facilities：城墙设施视图，魔法塔作为设施放进它的塔台挂点；视图由调用方创建和布局，先于本类的 layout。
    void init(ax::Node* battleRoot, ax::Node* projectiles, WallFacilityView* facilities);
    void layout(const ax::Rect& field, const ax::Vec2& wall);
    void setFacilities(int towers, float lavaWidth, bool hasMachine = false);
    // 调试预览：不管城防成长，直接按这个宽度显示熔岩带（只改画面，不改伤害）。负数表示回到跟随游戏。
    void previewLava(float width);
    // 回到游戏本来的状态：熔岩跟随城防成长，魔法塔按成长数量重新放回塔台（盖掉塔台上手摆的设施）。
    void showGameFacilities();
    void drawProjectiles(const CastleDefenseModel& model);
    void clearProjectiles();
    SpellPoint towerMuzzle(int index) const;
    // 熔岩带在战场坐标里的矩形（没有熔岩时是空矩形）。战场背景据此为熔岩河留出河道、画河岸。
    const ax::Rect& lavaBand() const { return _band; }
    // 熔岩带每次重新摆放（宽度变了、布局变了）后调用，参数就是新的带矩形。
    void setBandListener(std::function<void(const ax::Rect&)> listener) { _bandListener = std::move(listener); }

private:
    void drawTowerFlashes(const CastleDefenseModel& model);
    void placeDressing();
    void placeTowers();
    void placeLava();
    bool _equipped = false;
    WallFacilityView* _facilities = nullptr;
    LavaView* _lava = nullptr;  // 岩浆带：动画由它自己驱动，这里只管摆在哪、多宽
    // 魔法弹：图集精灵池，每帧只更新位置和朝向，用不到的隐藏。
    EffectLayers _flashes;
    ax::Node* _bolts = nullptr;
    std::vector<IconView*> _boltPool;
    ax::Rect _field;
    ax::Vec2 _wall;
    int _towerCount = 0;
    float _lavaWidth = 0;
    float _lavaPreview = -1.0f;  // 负数：没有预览，显示 _lavaWidth
    ax::Rect _band = ax::Rect::ZERO;
    std::function<void(const ax::Rect&)> _bandListener;
};

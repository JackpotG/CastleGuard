#pragma once

#include "Scene/WallFacilitySlots.h"
#include "UI/SceneryWind.h"
#include "axmol.h"

#include <array>

class FlameView;
class IconView;

// 城墙上的设施：每个挂点（wall_facility::Slot）至多放一件设施，显示成图集精灵，火盆带火焰。
// 只管“放了什么、画在哪”；设施有没有战斗效果由别的模块决定（魔法塔由 CastleDefenseView 放进来）。
// 节点放在战场坐标系里（与 _battleRoot 同一坐标），挂点位置由可见区域与墙的远端边缘推出。
class WallFacilityView : public ax::Node
{
public:
    static WallFacilityView* create(bool illustrated = false);

    // 告诉视图墙在哪里；已经放下的设施随之重新摆放。
    void layout(const ax::Rect& viewport, float wallTop);

    // 在挂点放一件设施；这个挂点不允许放它时返回 false 且不改变任何东西。Kind::None 表示清空。
    bool place(wall_facility::Slot slot, wall_facility::Kind kind);
    void advanceWind(float delta);
    wall_facility::Kind kindAt(wall_facility::Slot slot) const;

    // 假如挂点放的是 kind，设计尺寸下相对设施底座的一个点（例如晶核）会落在哪里（战场坐标）。
    // 与挂点现在放没放东西无关，所以设施还没放下时也能先算出发射点。
    ax::Vec2 pointOn(wall_facility::Slot slot, wall_facility::Kind kind, const ax::Vec2& designOffset) const;

private:
    struct Mount
    {
        wall_facility::Kind kind = wall_facility::Kind::None;
        IconView* icon = nullptr;
        FlameView* flame = nullptr;
        ax::Node* plate = nullptr;
        ax::Sprite* art = nullptr;
        ax::Sprite* fire = nullptr;
        ax::Node* banner = nullptr;
    };

    bool init() override;
    void refresh(wall_facility::Slot slot);

    std::array<Mount, wall_facility::SLOT_COUNT> _mounts;
    SceneryWind _wind;
    float _elapsed = 0;
    ax::Rect _viewport;
    float _wallTop = 0.0f;
    bool _laidOut = false;
    bool _illustrated = false;
    void refreshIllustration(wall_facility::Slot slot, Mount& mount);
};

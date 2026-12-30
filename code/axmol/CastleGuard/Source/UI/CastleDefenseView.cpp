#include "UI/CastleDefenseView.h"

#include "Scene/MoatArt.h"
#include "Scene/KingdomLayout.h"
#include "Scene/WallFacilityArt.h"
#include "UI/WallFacilityView.h"
#include "UI/HudFrames.h"
#include "UI/IconView.h"
#include "UI/LavaView.h"

#include <algorithm>
#include <cmath>

using namespace ax;

namespace
{
using wall_facility::Kind;
using wall_facility::Slot;

// 熔岩带两端各伸出屏幕之外的距离，要不小于带两端元素淡出的距离（lava_flow::EDGE_FADE），
// 这样淡入淡出和绕回都发生在屏幕外。
static_assert(moat_art::OVERSCAN >= lava_flow::EDGE_FADE, "overscan must cover the edge fade");

// 第 index 座魔法塔站在哪个塔台挂点上（0 左、1 右）。
Slot towerSlot(int index)
{
    return index == 1 ? Slot::TowerRight : Slot::TowerLeft;
}

bool isRuneTower(Kind kind)
{
    return kind == Kind::RuneTower || kind == Kind::RuneTowerReinforced;
}
}  // namespace

void CastleDefenseView::init(Node* battleRoot, Node* projectiles, WallFacilityView* facilities)
{
    // 岩浆画在战场角色之后；魔法塔随城墙设施留在城墙所在的层。
    _facilities = facilities;
    _lava = LavaView::create();
    battleRoot->addChild(_lava, 1);
    _bolts = Node::create();
    projectiles->addChild(_bolts, 1);
    _flashes.init(projectiles, 2);
    placeDressing();
}

void CastleDefenseView::layout(const Rect& field, const Vec2& wall)
{
    _field = field;
    _wall = wall;
    placeLava();
}

SpellPoint CastleDefenseView::towerMuzzle(int index) const
{
    // 发射点是晶核：不论塔台上现在有没有塔，都按魔法塔的尺寸算，这样出怪前就能把发射点交给城防模型。
    const auto core = _facilities->pointOn(towerSlot(index), Kind::RuneTower,
                                           Vec2(0.0f, wall_facility_art::RUNE_TOWER_CORE_HEIGHT));
    return {core.x, core.y};
}

void CastleDefenseView::setFacilities(int towers, float lavaWidth, bool hasMachine)
{
    const bool equipped = hasMachine || towers > 0;
    if (_equipped != equipped)
    {
        _equipped = equipped;
        placeDressing();
    }
    towers = std::clamp(towers, 0, 2);
    if (towers == _towerCount && lavaWidth == _lavaWidth) return;
    _towerCount = towers;
    _lavaWidth = lavaWidth;
    placeTowers();
    placeLava();
}

void CastleDefenseView::previewLava(float width)
{
    _lavaPreview = width < 0.0f ? -1.0f : width;
    placeLava();
}

void CastleDefenseView::showGameFacilities()
{
    _lavaPreview = -1.0f;
    placeDressing();
    placeTowers();
    placeLava();
}

void CastleDefenseView::placeDressing()
{
    if (!_equipped)
    {
        for (const auto& ornament : wall_facility::defaultDressing())
            _facilities->place(ornament.slot, ornament.kind);
        return;
    }
    // 工匠进驻后步道换上弩炮、油锅，塔台仍按实际解锁数量单独布置。
    for (const auto& ornament : wall_facility::showcase())
        if (!isRuneTower(ornament.kind)) _facilities->place(ornament.slot, ornament.kind);
}

void CastleDefenseView::placeTowers()
{
    for (int i = 0; i < 2; ++i)
    {
        const Slot slot = towerSlot(i);
        if (i < _towerCount)
            _facilities->place(slot, _towerCount == 2 ? Kind::RuneTowerReinforced : Kind::RuneTower);
        else if (isRuneTower(_facilities->kindAt(slot)))
            _facilities->place(slot, Kind::None);  // 只收回自己的塔，别的设施（例如手动摆的弩炮）不动
    }
}

void CastleDefenseView::placeLava()
{
    const float width = _lavaPreview >= 0.0f ? _lavaPreview : _lavaWidth;
    if (width <= 0)
    {
        _band = Rect::ZERO;
    }
    else
    {
        // 岩浆带贴着城墙远端的边缘，向外 lavaWidth 个单位，横向铺满战场。
        // 它是一条横穿战场的壕沟：两端各伸出屏幕之外一段（超出部分被视口裁掉），看上去一直延伸下去，没有端头。
        const float inset = std::min(4.0f, width * .1f);
        const float left = _field.getMinX() - moat_art::OVERSCAN;
        const float right = _field.getMaxX() + moat_art::OVERSCAN;
        const float bottom = _wall.y + inset;
        _band = Rect(left, bottom, right - left, _wall.y + width - bottom);
    }
    _lava->setBand(_band);
    if (_bandListener) _bandListener(_band);
}

void CastleDefenseView::clearProjectiles()
{
    _flashes.clear();
    for (auto* bolt : _boltPool)
        bolt->setVisible(false);
}

void CastleDefenseView::drawTowerFlashes(const CastleDefenseModel& model)
{
    // 王城视角下晶核距屏顶很近。弹离开画面后，发射点仍短暂留光。
    const float scale = kingdom_layout::wallScale(_field.size);
    for (int i = 0; i < _towerCount; ++i)
    {
        const auto age = model.towerShotAge(i);
        if (!age || *age >= .23f) continue;
        const auto muzzle = towerMuzzle(i);
        const Vec2 center(muzzle.x, muzzle.y);
        const float life = 1 - *age / .23f;
        const float halo = scale * (1.2f + .85f * (1 - life));
        _flashes.draw("oath-glow-ice", center, halo, halo, 0, life * life);
        _flashes.draw("shot-star", center, scale * (1.15f - .35f * life), scale * life,
                      .55f * (1 - life), life, 0xc3fcff);
    }
    _flashes.finish();
}

void CastleDefenseView::drawProjectiles(const CastleDefenseModel& model)
{
    drawTowerFlashes(model);
    const auto& bolts = model.bolts();
    while (_boltPool.size() < bolts.size())
    {
        auto* view = IconView::create();
        view->show(HudFrames::MAGIC_BOLT);
        _bolts->addChild(view);
        _boltPool.push_back(view);
    }
    for (size_t index = 0; index < _boltPool.size(); ++index)
    {
        auto* view = _boltPool[index];
        if (index >= bolts.size())
        {
            view->setVisible(false);
            continue;
        }
        const auto& bolt = bolts[index];
        view->setVisible(true);
        view->setPosition(Vec2(bolt.position.x, bolt.position.y));
        // 弹图朝 +x、拖尾朝 -x；Axmol 的旋转角顺时针为正，所以取飞行方向角的相反数。
        view->setRotation(-std::atan2(bolt.direction.y, bolt.direction.x) * (180.0f / 3.14159265f));
    }
}

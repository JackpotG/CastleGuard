#include "UI/CastleDefenseView.h"
#include "Scene/WallFacilityArt.h"
#include "UI/WallFacilityView.h"
#include "UI/HudFrames.h"
#include "UI/IconView.h"

#include <algorithm>
#include <cmath>

using namespace ax;

namespace
{
using wall_facility::Kind;
using wall_facility::Slot;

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

void CastleDefenseView::init(Node* battleRoot, WallFacilityView* facilities)
{
    // 岩浆画在战场角色之后；魔法塔随城墙设施留在城墙所在的层。
    _facilities = facilities;
    _lava = DrawNode::create();
    battleRoot->addChild(_lava, 1);
    _bolts = Node::create();
    battleRoot->addChild(_bolts, 4);
}

void CastleDefenseView::layout(const Rect& field, const Vec2& wall)
{
    _field = field;
    _wall = wall;
    drawLava();
}

SpellPoint CastleDefenseView::towerMuzzle(int index) const
{
    // 发射点是晶核：不论塔台上现在有没有塔，都按魔法塔的尺寸算，这样出怪前就能把发射点交给城防模型。
    const auto core = _facilities->pointOn(towerSlot(index), Kind::RuneTower,
                                           Vec2(0.0f, wall_facility_art::RUNE_TOWER_CORE_HEIGHT));
    return {core.x, core.y};
}

void CastleDefenseView::setFacilities(int towers, float lavaWidth)
{
    towers = std::clamp(towers, 0, 2);
    if (towers == _towerCount && lavaWidth == _lavaWidth) return;
    _towerCount = towers;
    _lavaWidth = lavaWidth;
    placeTowers();
    drawLava();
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

void CastleDefenseView::drawLava()
{
    _lava->clear();
    if (_lavaWidth > 0)
    {
        const float inset = std::min(4.0f, _lavaWidth * .1f);
        const Vec2 lo(_field.getMinX() + 5, _wall.y + inset);
        const Vec2 hi(_field.getMaxX() - 5, _wall.y + _lavaWidth);
        const float intensity = std::clamp(_lavaWidth / 120.0f, 0.0f, 1.0f);
        _lava->drawSolidRect(lo, hi, Color4F(.39f + .11f * intensity, .10f + .04f * intensity, .04f, .90f));
        _lava->drawRect(lo, hi, Color4F(.95f, .39f, .08f, 1), 3);
        for (float x = lo.x + 14; x < hi.x; x += 26)
            for (float y = lo.y + 10; y < hi.y; y += 20)
                _lava->drawSolidCircle(Vec2(x, y), 4, 0, 8, Color4F(1, .61f, .13f, .85f));
    }
}

void CastleDefenseView::clearProjectiles()
{
    for (auto* bolt : _boltPool)
        bolt->setVisible(false);
}

void CastleDefenseView::drawProjectiles(const std::vector<MagicBolt>& bolts)
{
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

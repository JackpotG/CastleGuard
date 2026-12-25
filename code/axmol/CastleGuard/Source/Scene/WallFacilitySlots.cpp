#include "Scene/WallFacilitySlots.h"

#include <algorithm>

using namespace ax;

namespace wall_facility
{
namespace
{
constexpr SlotInfo SLOTS[SLOT_COUNT] = {
    {Slot::TowerLeft, "左塔台", Place::Deck},     {Slot::TowerRight, "右塔台", Place::Deck},
    {Slot::WalkLeft, "左步道", Place::Walk},      {Slot::WalkRight, "右步道", Place::Walk},
    {Slot::ParapetLeft, "左墙角", Place::Parapet}, {Slot::ParapetRight, "右墙角", Place::Parapet},
};

constexpr KindInfo KINDS[KIND_COUNT] = {
    {Kind::None, "空", 0, 0, false},
    {Kind::RuneTower, "魔法塔", 70, 86, true},
    {Kind::RuneTowerReinforced, "加固魔法塔", 70, 86, true},
    {Kind::Ballista, "弩炮", 64, 52, false},
    {Kind::Cauldron, "滚油锅", 54, 56, false},
    {Kind::Brazier, "火盆", 42, 62, false},
    {Kind::Banner, "战旗", 40, 78, false},
};

// 步道和墙角两类挂点相对城墙平台的位置与范围（占平台进深、可见宽度的比例）。
constexpr float WALK_X_RATIO = 0.306f;        // 步道挂点离同侧屏幕边的距离占宽度的比例
constexpr float WALK_WIDTH_RATIO = 0.098f;  // 让火盆落在角塔与圣弓展翼边界之间
constexpr float WALK_BASE_RATIO = 0.30f;     // 设施底座离平台近端的距离占进深的比例
constexpr float PARAPET_X_RATIO = 0.085f;
constexpr float PARAPET_WIDTH_RATIO = 0.12f;
constexpr float PARAPET_BASE_FROM_PLATFORM = 66.0f;  // 高过补给箱的顶端
constexpr float PARAPET_BOX_HEIGHT = 48.0f;
constexpr float DECK_BASE_RATIO = 0.37f;     // 塔顶平台上，设施底座在平台进深里的位置
constexpr float DECK_HEIGHT_FIT = 0.58f;     // 魔法塔高度最多占平台进深的比例
constexpr float OPEN_HEIGHT_FIT = 0.92f;

bool isRight(Slot slot)
{
    return slot == Slot::TowerRight || slot == Slot::WalkRight || slot == Slot::ParapetRight;
}

float platformBase(const Rect& viewport, float wallTop)
{
    return wallTop - castle_world_layout::platformDepth(viewport.size);
}

float centerX(Slot slot, const Rect& viewport, float ratio)
{
    return isRight(slot) ? viewport.getMaxX() - viewport.size.width * ratio
                         : viewport.getMinX() + viewport.size.width * ratio;
}
}  // namespace

const SlotInfo& info(Slot slot)
{
    return SLOTS[static_cast<int>(slot)];
}

const KindInfo& info(Kind kind)
{
    return KINDS[static_cast<int>(kind)];
}

bool allows(Slot slot, Kind kind)
{
    if (kind == Kind::None) return true;
    return !info(kind).deckOnly || info(slot).place == Place::Deck;
}

std::array<Placement, 4> defaultDressing()
{
    return {{{Slot::WalkLeft, Kind::Brazier},
             {Slot::WalkRight, Kind::Brazier},
             {Slot::ParapetLeft, Kind::Banner},
             {Slot::ParapetRight, Kind::Banner}}};
}

std::array<Placement, SLOT_COUNT> showcase()
{
    return {{{Slot::TowerLeft, Kind::RuneTower},
             {Slot::TowerRight, Kind::RuneTowerReinforced},
             {Slot::WalkLeft, Kind::Ballista},
             {Slot::WalkRight, Kind::Cauldron},
             {Slot::ParapetLeft, Kind::Brazier},
             {Slot::ParapetRight, Kind::Banner}}};
}

Rect box(Slot slot, const Rect& viewport, float wallTop)
{
    const float depth = castle_world_layout::platformDepth(viewport.size);
    const float base = platformBase(viewport, wallTop);
    switch (info(slot).place)
    {
    case Place::Deck:
        return castle_world_layout::cornerTowerDeck(viewport, wallTop, isRight(slot));
    case Place::Walk:
    {
        const float width = viewport.size.width * WALK_WIDTH_RATIO;
        return Rect(centerX(slot, viewport, WALK_X_RATIO) - width * 0.5f, base + 8.0f, width, depth * 0.8f);
    }
    case Place::Parapet:
        break;
    }
    const float width = viewport.size.width * PARAPET_WIDTH_RATIO;
    return Rect(centerX(slot, viewport, PARAPET_X_RATIO) - width * 0.5f, base + PARAPET_BASE_FROM_PLATFORM - 2.0f,
                width, PARAPET_BOX_HEIGHT);
}

Vec2 anchor(Slot slot, const Rect& viewport, float wallTop)
{
    const Rect area = box(slot, viewport, wallTop);
    switch (info(slot).place)
    {
    case Place::Deck:
        return Vec2(area.getMidX(), area.getMinY() + area.size.height * DECK_BASE_RATIO);
    case Place::Walk:
        return Vec2(area.getMidX(),
                    platformBase(viewport, wallTop) + castle_world_layout::platformDepth(viewport.size) * WALK_BASE_RATIO);
    case Place::Parapet:
        break;
    }
    return Vec2(area.getMidX(), platformBase(viewport, wallTop) + PARAPET_BASE_FROM_PLATFORM);
}

float fitScale(Slot slot, Kind kind, const Rect& viewport, float wallTop)
{
    if (kind == Kind::None) return 1.0f;
    const Rect area = box(slot, viewport, wallTop);
    const KindInfo& foot = info(kind);
    const float heightFit = info(slot).place == Place::Deck ? DECK_HEIGHT_FIT : OPEN_HEIGHT_FIT;
    return std::min({1.0f, area.size.width * 0.80f / foot.footWidth, area.size.height * heightFit / foot.footHeight});
}
}  // namespace wall_facility

#pragma once

#include "Scene/CastleWorldLayout.h"
#include "axmol.h"

#include <array>

// 城墙设施挂点：墙顶上预先规划好的几处“可以放设施的位置”，和放什么设施的规则。
// 这里只管几何与规则（哪个挂点在哪、能放什么、放下去多大），不管怎么画、也不管设施有没有战斗效果：
// 画法见 WallFacilityArt / WallFacilityView，战斗效果由各自的规则模块（例如魔法塔归 CastleDefenseModel）决定。
// 坐标都由墙的远端边缘 wallTop（怪物接触城墙的那条线）和可见区域推出，所以城内坐标和战场坐标都能用，
// 只要把对应的 wallTop 传进来。
namespace wall_facility
{
enum class Slot
{
    TowerLeft,    // 左角塔的塔顶平台
    TowerRight,   // 右角塔的塔顶平台
    WalkLeft,     // 墙顶步道，左角塔与弓座之间
    WalkRight,    // 墙顶步道，弓座与右角塔之间
    ParapetLeft,  // 外侧墙垛后的角落，靠近敌方一侧
    ParapetRight,
};
inline constexpr int SLOT_COUNT = 6;

enum class Kind
{
    None,
    RuneTower,           // 魔法塔：有战斗效果，晶核是魔法弹的发射点
    RuneTowerReinforced, // 加固魔法塔：两座塔同时存在时的样式
    Ballista,            // 弩炮：只有外观，尚无战斗效果
    Cauldron,            // 滚油锅：只有外观，尚无战斗效果
    Brazier,             // 火盆：氛围设施
    Banner,              // 战旗：氛围设施
};
inline constexpr int KIND_COUNT = 7;

enum class Place
{
    Deck,     // 角塔平台
    Walk,     // 墙顶步道
    Parapet,  // 外侧墙垛后
};

struct SlotInfo
{
    Slot slot;
    const char* name;  // 开发面板里显示的名字
    Place place;
};

struct KindInfo
{
    Kind kind;
    const char* name;
    float footWidth;   // 设施设计尺寸下占地宽度
    float footHeight;  // 设施设计尺寸下的高度（含光晕）
    bool deckOnly;     // 只能立在角塔平台上
};

const SlotInfo& info(Slot slot);
const KindInfo& info(Kind kind);
inline Slot slotAt(int index) { return static_cast<Slot>(index); }
inline Kind kindAt(int index) { return static_cast<Kind>(index); }

// 这个挂点能不能放这种设施。空设施（清空）任何挂点都允许。
bool allows(Slot slot, Kind kind);

// 开局默认的陈设：火盆立在步道上、战旗插在墙角。它们只让城墙看上去有人驻守，没有任何战斗效果；
// 塔台上的魔法塔不在这里，由城防成长决定（CastleDefenseView）。
struct Placement
{
    Slot slot;
    Kind kind;
};
std::array<Placement, 4> defaultDressing();

// 展台：每种设施各摆一件，六个挂点全部用上，用来一次看遍所有设施的样式。
// 两座塔台各放一种魔法塔（普通款在左、加固款在右），所以它不是任何一种真实的成长状态。
std::array<Placement, SLOT_COUNT> showcase();

// 挂点的可用范围（决定设施缩放）与底座中心（设施的“脚”落在这里）。
ax::Rect box(Slot slot, const ax::Rect& viewport, float wallTop);
ax::Vec2 anchor(Slot slot, const ax::Rect& viewport, float wallTop);

// 设施放进挂点后的缩放：不超过设计尺寸，并保证放得进挂点范围。
float fitScale(Slot slot, Kind kind, const ax::Rect& viewport, float wallTop);
}  // namespace wall_facility

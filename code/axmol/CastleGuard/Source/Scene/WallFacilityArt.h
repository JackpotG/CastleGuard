#pragma once

#include "Scene/WallFacilitySlots.h"
#include "UI/IconSheet.h"
#include "axmol.h"

#include <vector>

// 城墙设施的美术：魔法塔、弩炮、滚油锅、火盆、战旗，以及火盆和城门火把共用的火焰。
// 矢量原稿是唯一图形来源：开发版导出器把它们烘焙进图集，运行时由 WallFacilityView 以精灵显示。
// 原稿的原点都在设施底座中心（设施的“脚”），y 向上，朝向敌方；设计尺寸即 wall_facility::KindInfo 里的占地。
namespace wall_facility_art
{
inline constexpr const char* FRAME_RUNE_TOWER = "facility/rune-tower";
inline constexpr const char* FRAME_RUNE_TOWER_REINFORCED = "facility/rune-tower-reinforced";
inline constexpr const char* FRAME_BALLISTA = "facility/ballista";
inline constexpr const char* FRAME_CAULDRON = "facility/cauldron";
inline constexpr const char* FRAME_BRAZIER = "facility/brazier";
inline constexpr const char* FRAME_BANNER = "facility/banner";
inline constexpr const char* FRAME_FLAME = "facility/flame";

// 魔法塔晶核离塔脚的高度，也是魔法弹的发射高度（按塔缩放）。
inline constexpr float RUNE_TOWER_CORE_HEIGHT = 67.0f;

struct Spec
{
    const char* frame;
    bool flame;            // 是否带一簇会摇曳的火焰
    ax::Vec2 flameOffset;  // 火焰底部相对设施底座的位置（设计尺寸）
};

// 每种设施用哪一帧、带不带火焰。Kind::None 没有画面，frame 为 nullptr。
const Spec& spec(wall_facility::Kind kind);

std::vector<IconSheet::Entry> sheetEntries();

// 火焰的矢量原稿（三层叠出明暗，底部在 offset 处）。熔岩带的火舌与火盆用同一份，保证样子一致。
void drawFlameShape(ax::DrawNode* node, const ax::Vec2& offset);
}  // namespace wall_facility_art

#pragma once

#include "UI/IconSheet.h"
#include "axmol.h"

#include <vector>

// 主城建筑的美术：军械所、研究院、城防营、民居、商铺、城堡工坊的矢量原稿与图集登记。
// 矢量原稿是唯一的图形来源（开发版导出器把它烘焙进主城图集页），建筑组件 CityBuildingView 以精灵显示。
// 原稿都按“占地矩形 bounds”的比例（u、v 取 0 到 1）书写，可以拉伸到任意占地；
// 烘焙时用设计分辨率下的占地尺寸，运行时按实际占地做横纵缩放。
namespace city_building_art
{
enum class Kind
{
    Armory,
    Academy,
    Wallworks,
    Cottage,
    TownShop,
    Workshop,
    OathTower
};

inline constexpr char FRAME_OATH_TOWER[] = "city/oath-tower";
inline constexpr char FRAME_ARMORY[] = "city/armory";
inline constexpr char FRAME_ACADEMY[] = "city/academy";
inline constexpr char FRAME_WALLWORKS[] = "city/wallworks";
inline constexpr const char* FRAME_WORKSHOP = "city/workshop";
inline constexpr const char* FRAME_WORKSHOP_SIGN = "city/workshop-sign";  // 工坊门前的盾旗，要盖在屋顶细线之上，单独成层
inline constexpr const char* FRAME_COTTAGE = "city/cottage";
inline constexpr const char* FRAME_TOWN_SHOP = "city/town-shop";

// 建筑本体的矢量原稿。
void draw(ax::DrawNode* art, Kind kind, const ax::Rect& bounds);
// 工坊的盾旗层。
void drawWorkshopSign(ax::DrawNode* art, const ax::Rect& bounds);

// 这种建筑登记的图集帧；没有登记的返回 nullptr。
const char* frameOf(Kind kind);
// 本体之上的另一层帧（目前只有工坊的盾旗）；没有返回 nullptr。
const char* signFrameOf(Kind kind);
// 烘焙时使用的占地尺寸（设计分辨率下它在主城里的实际大小）；运行时按实际占地 / 此尺寸缩放。
ax::Size referenceSize(Kind kind);

std::vector<IconSheet::Entry> sheetEntries();
}  // namespace city_building_art

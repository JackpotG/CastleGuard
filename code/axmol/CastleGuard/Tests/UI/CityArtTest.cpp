#include "Scene/CityGroundArt.h"
#include "Scene/CityLayout.h"
#include "UI/CityBuildingArt.h"
#include "UI/IconSheet.h"
#include "doctest/doctest.h"

#include <vector>

namespace
{
using city_building_art::Kind;

// 常见的可见区域：设计分辨率、较窄的手机、较高的屏、带偏移的原点（预览窗口）、大屏。
std::vector<ax::Rect> viewports()
{
    return {ax::Rect(0, 0, 720, 1280), ax::Rect(0, 0, 540, 960), ax::Rect(0, 0, 800, 1300), ax::Rect(40, 12, 720, 1280),
            ax::Rect(0, 0, 1080, 1920)};
}

bool apart(const ax::Rect& a, const ax::Rect& b)
{
    return a.getMaxX() <= b.getMinX() || b.getMaxX() <= a.getMinX() || a.getMaxY() <= b.getMinY() ||
           b.getMaxY() <= a.getMinY();
}
}  // namespace

TEST_SUITE("CityArt")
{
    TEST_CASE("the city frames are registered on the city atlas page")
    {
        for (const char* frame : {city_building_art::FRAME_WORKSHOP, city_building_art::FRAME_WORKSHOP_SIGN,
                                  city_building_art::FRAME_COTTAGE, city_building_art::FRAME_TOWN_SHOP,
                                  city_building_art::FRAME_ARMORY, city_building_art::FRAME_ACADEMY,
                                  city_building_art::FRAME_WALLWORKS,
                                  city_ground_art::FRAME_DISC})
        {
            INFO(frame);
            const auto* entry = IconSheet::find(frame);
            REQUIRE(entry != nullptr);
            CHECK(entry->page == IconSheet::PAGE_CITY);
            CHECK(IconSheet::cellWidth(*entry) > 0);
            CHECK(IconSheet::cellHeight(*entry) > 0);
        }
        // 圆盘是着色帧：烘焙成白色，显示时用颜色着色；半径按参考半径缩放。
        const auto* disc = IconSheet::find(city_ground_art::FRAME_DISC);
        CHECK(disc->tinted);
        CHECK(disc->reference == doctest::Approx(city_ground_art::DISC_REFERENCE));
    }

    TEST_CASE("all building styles have a sprite frame")
    {
        for (const Kind kind : {Kind::Workshop, Kind::OathTower, Kind::Cottage, Kind::TownShop, Kind::Armory, Kind::Academy, Kind::Wallworks})
        {
            REQUIRE(city_building_art::frameOf(kind) != nullptr);
            CHECK(IconSheet::find(city_building_art::frameOf(kind)) != nullptr);
        }
        CHECK(city_building_art::signFrameOf(Kind::Workshop) != nullptr);
        for (const Kind kind : {Kind::Armory, Kind::Academy, Kind::Wallworks, Kind::Cottage, Kind::TownShop})
            CHECK(city_building_art::signFrameOf(kind) == nullptr);
    }

    TEST_CASE("at the design resolution a building is displayed at exactly its baked size")
    {
        const ax::Rect design(0, 0, 720, 1280);
        const auto workshop = city_layout::workshopBounds(design);
        CHECK(workshop.size.width == doctest::Approx(city_building_art::referenceSize(Kind::Workshop).width));
        CHECK(workshop.size.height == doctest::Approx(city_building_art::referenceSize(Kind::Workshop).height));
        for (const Kind kind : {Kind::Cottage, Kind::TownShop})
        {
            const auto bounds = kind == Kind::Cottage ? city_layout::cottageBounds(design) : city_layout::townShopBounds(design);
            CHECK(bounds.size.width == doctest::Approx(city_building_art::referenceSize(kind).width));
            CHECK(bounds.size.height == doctest::Approx(city_building_art::referenceSize(kind).height));
        }
    }

    TEST_CASE("the buildings and the reserved plot sit inside the screen without overlapping each other")
    {
        for (const auto& viewport : viewports())
        {
            INFO(viewport.size.width << "x" << viewport.size.height);
            const auto workshop = city_layout::workshopBounds(viewport);
            const auto tower = city_layout::oathTowerBounds(viewport);
            CHECK(tower.getMinY() == doctest::Approx(workshop.getMinY()));
            CHECK(tower.getMidX() + workshop.getMidX() == doctest::Approx(2*viewport.getMidX()));
            const auto cottage = city_layout::cottageBounds(viewport);
            const auto shop = city_layout::townShopBounds(viewport);
            const auto plotCenter = city_layout::futurePlotCenter(viewport);
            const auto plotHalf = city_layout::futurePlotHalfSize(viewport.size);
            const ax::Rect plot(plotCenter.x - plotHalf.width, plotCenter.y - plotHalf.height, plotHalf.width * 2,
                                plotHalf.height * 2);
            for (const auto& rect : {workshop, tower, cottage, shop, plot})
            {
                CHECK(rect.getMinX() >= viewport.getMinX());
                CHECK(rect.getMaxX() <= viewport.getMaxX());
                CHECK(rect.getMinY() >= viewport.getMinY());
                CHECK(rect.getMaxY() <= viewport.getMaxY());
            }
            for (const auto& other : {workshop, cottage, shop, plot}) CHECK(apart(tower, other));
            CHECK(apart(workshop, cottage));
            CHECK(apart(workshop, shop));
            CHECK(apart(workshop, plot));
            CHECK(apart(cottage, shop));
            CHECK(apart(cottage, plot));
            CHECK(apart(shop, plot));
        }
    }

    TEST_CASE("the ground discs: one plaza of three layers, six two-tone trees, and the plot dot")
    {
        for (const auto& viewport : viewports())
        {
            INFO(viewport.size.width << "x" << viewport.size.height);
            const auto discs = city_ground_art::discs(viewport);
            REQUIRE(discs.size() == 3 + 6 * 2 + 1);
            for (const auto& disc : discs)
            {
                CHECK(disc.radius > 0.0f);
                CHECK(disc.center.x >= viewport.getMinX());
                CHECK(disc.center.x <= viewport.getMaxX());
                CHECK(disc.center.y >= viewport.getMinY());
                CHECK(disc.center.y <= viewport.getMaxY());
            }
            // 广场三层同心，由外向内越来越小
            CHECK(discs[0].center.x == doctest::Approx(discs[1].center.x));
            CHECK(discs[0].center.y == doctest::Approx(discs[2].center.y));
            CHECK(discs[0].radius > discs[1].radius);
            CHECK(discs[1].radius > discs[2].radius);
            // 每棵树先画深色大盘、再画偏上偏左的浅色小盘
            for (size_t tree = 0; tree < 6; ++tree)
            {
                const auto& dark = discs[3 + tree * 2];
                const auto& light = discs[3 + tree * 2 + 1];
                CHECK(dark.radius > light.radius);
                CHECK(light.center.x < dark.center.x);
                CHECK(light.center.y > dark.center.y);
            }
            // 圆点盖在预留位的中心
            CHECK(discs.back().center.x == doctest::Approx(city_layout::futurePlotCenter(viewport).x));
            CHECK(discs.back().center.y == doctest::Approx(city_layout::futurePlotCenter(viewport).y));
        }
    }

    TEST_CASE("disc sizes follow the screen width")
    {
        const auto wide = city_ground_art::discs(ax::Rect(0, 0, 720, 1280));
        const auto narrow = city_ground_art::discs(ax::Rect(0, 0, 360, 1280));
        REQUIRE(wide.size() == narrow.size());
        for (size_t index = 0; index < wide.size(); ++index)
            CHECK(narrow[index].radius == doctest::Approx(wide[index].radius * 0.5f));
    }
}

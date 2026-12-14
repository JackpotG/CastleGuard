#include "Scene/CastleWallArt.h"
#include "Scene/CastleWorldLayout.h"
#include "Scene/WallFacilityArt.h"
#include "Scene/WallFacilitySlots.h"
#include "UI/IconSheet.h"
#include "doctest/doctest.h"

#include <algorithm>
#include <set>

namespace
{
using wall_facility::Kind;
using wall_facility::Slot;

// 常见的可见区域：设计分辨率、较窄的手机、带偏移的原点（预览窗口）。
struct Screen
{
    ax::Rect viewport;
    float wallTop;
};

std::vector<Screen> screens()
{
    std::vector<Screen> result;
    for (const ax::Rect& viewport : {ax::Rect(0, 0, 720, 1280), ax::Rect(0, 0, 540, 960), ax::Rect(0, 0, 800, 1300),
                                     ax::Rect(40, 12, 720, 1280), ax::Rect(0, 0, 1080, 1920)})
        result.push_back({viewport, viewport.origin.y + castle_world_layout::obliqueWallTop(viewport.size)});
    return result;
}
}  // namespace

TEST_SUITE("CastleWallArt")
{
    TEST_CASE("every wall piece is registered in the atlas with a non-empty cell")
    {
        using namespace castle_wall_art;
        for (const char* frame : {FRAME_FACE, FRAME_WALK, FRAME_MERLON_OUTER, FRAME_MERLON_INNER, FRAME_BARBICAN_HALF,
                                  FRAME_TOWER_FACE, FRAME_TOWER_DECK, FRAME_GATE_HALF, FRAME_PLAQUE, FRAME_BOW_STATION})
        {
            INFO(frame);
            const auto* entry = IconSheet::find(frame);
            REQUIRE(entry != nullptr);
            CHECK(IconSheet::cellWidth(*entry) > 0);
            CHECK(IconSheet::cellHeight(*entry) > 0);
        }
    }

    TEST_CASE("brick tiles cover the full width and stretch only slightly across phone widths")
    {
        using namespace castle_wall_art;
        for (float width = 540.0f; width <= 1100.0f; width += 10.0f)
        {
            INFO(width);
            const int count = tileCount(width);
            CHECK(count >= 1);
            CHECK(tileWidth(width) * static_cast<float>(count) == doctest::Approx(width));
            const float stretch = tileWidth(width) / TILE_WIDTH;
            CHECK(stretch >= 0.75f);
            CHECK(stretch <= 1.34f);
        }
        CHECK(tileCount(1.0f) == 1);  // 再窄也至少一块
        CHECK(tileCount(720.0f) == 6);
    }

    TEST_CASE("the level plaque hangs outside the left gate torch and clear of the corner tower on every screen shape")
    {
        const struct { float width, height; } screens[] = {{360, 1280}, {540, 960}, {720, 1280}, {1100, 1280}, {1280, 720}};
        for (const auto& screen : screens)
        {
            INFO(screen.width << "x" << screen.height);
            const float unit = screen.width / castle_wall_art::REF_WIDTH;
            const float half = castle_wall_art::PLAQUE_WIDTH * castle_wall_art::plaqueScale(screen.width, screen.height) * 0.5f;
            const float offset = castle_wall_art::plaqueOffsetX(screen.width, screen.height);
            // 铭牌右缘（靠门的一侧）在火把左缘之外，不压住火把。
            const float torchOuterEdge = (castle_wall_art::TORCH_OFFSET_X + castle_wall_art::TORCH_HALF_WIDTH) * unit;
            CHECK(offset - half >= torchOuterEdge);
            // 铭牌左缘（靠外的一侧）不碰角塔：角塔内缘离中线 0.245 倍屏宽。
            const float towerInnerEdge = screen.width * (0.5f - castle_world_layout::TOWER_INSET_RATIO -
                                                         castle_world_layout::TOWER_WIDTH_RATIO);
            CHECK(offset + half < towerInnerEdge);
        }
    }

    TEST_CASE("the nominal piece sizes match the layout ratios the old vector wall used")
    {
        using namespace castle_wall_art;
        CHECK(FACE_HEIGHT == doctest::Approx(REF_HEIGHT * 0.08f));
        CHECK(WALK_HEIGHT == doctest::Approx(REF_HEIGHT * 0.10f));
        CHECK(TOWER_WIDTH == doctest::Approx(REF_WIDTH * 0.105f));
        CHECK(GATE_OPENING_WIDTH == doctest::Approx(REF_WIDTH * 0.17f));
        // 墙面的高度比例与布局共用，不会各改各的。
        const ax::Size size(720.0f, 1280.0f);
        CHECK(castle_world_layout::faceHeight(size) == doctest::Approx(FACE_HEIGHT));
        CHECK(castle_world_layout::platformDepth(size) == doctest::Approx(WALK_HEIGHT));
    }
}

TEST_SUITE("WallFacilityArt")
{
    TEST_CASE("every placeable kind has a drawn frame, and only the empty kind has none")
    {
        for (int index = 0; index < wall_facility::KIND_COUNT; ++index)
        {
            const Kind kind = wall_facility::kindAt(index);
            INFO(wall_facility::info(kind).name);
            const auto& spec = wall_facility_art::spec(kind);
            if (kind == Kind::None)
            {
                CHECK(spec.frame == nullptr);
                continue;
            }
            REQUIRE(spec.frame != nullptr);
            CHECK(IconSheet::find(spec.frame) != nullptr);
            if (spec.flame)
                CHECK(IconSheet::find(wall_facility_art::FRAME_FLAME) != nullptr);
        }
    }

    TEST_CASE("the brazier carries a flame, and the rune tower keeps its original core height")
    {
        CHECK(wall_facility_art::spec(Kind::Brazier).flame);
        CHECK_FALSE(wall_facility_art::spec(Kind::Banner).flame);
        CHECK(wall_facility_art::RUNE_TOWER_CORE_HEIGHT == doctest::Approx(67.0f));
        // 加固款与普通款占地相同，所以城防可以在两者之间切换而发射点不动。
        CHECK(wall_facility::info(Kind::RuneTower).footWidth == wall_facility::info(Kind::RuneTowerReinforced).footWidth);
        CHECK(wall_facility::info(Kind::RuneTower).footHeight == wall_facility::info(Kind::RuneTowerReinforced).footHeight);
    }
}

TEST_SUITE("WallFacilitySlots")
{
    TEST_CASE("every slot anchor lies inside the visible area, left slots left of centre and right slots right")
    {
        for (const auto& screen : screens())
            for (int index = 0; index < wall_facility::SLOT_COUNT; ++index)
            {
                const Slot slot = wall_facility::slotAt(index);
                INFO(wall_facility::info(slot).name << " in " << screen.viewport.size.width << "x" << screen.viewport.size.height);
                const ax::Vec2 anchor = wall_facility::anchor(slot, screen.viewport, screen.wallTop);
                CHECK(anchor.x > screen.viewport.getMinX());
                CHECK(anchor.x < screen.viewport.getMaxX());
                CHECK(anchor.y > screen.viewport.getMinY());
                CHECK(anchor.y < screen.wallTop);  // 设施站在墙顶平台上，不越过怪物接触城墙的那条线
                const bool right = slot == Slot::TowerRight || slot == Slot::WalkRight || slot == Slot::ParapetRight;
                if (right)
                    CHECK(anchor.x > screen.viewport.getMidX());
                else
                    CHECK(anchor.x < screen.viewport.getMidX());
            }
    }

    TEST_CASE("a tower slot reproduces the rune tower position and scale the defense view used before")
    {
        for (const auto& screen : screens())
            for (const bool right : {false, true})
            {
                const Slot slot = right ? Slot::TowerRight : Slot::TowerLeft;
                const auto deck = castle_world_layout::cornerTowerDeck(screen.viewport, screen.wallTop, right);
                const ax::Vec2 anchor = wall_facility::anchor(slot, screen.viewport, screen.wallTop);
                CHECK(anchor.x == doctest::Approx(deck.getMidX()));
                CHECK(anchor.y == doctest::Approx(deck.getMinY() + deck.size.height * 0.37f));
                const float legacy = std::min({1.0f, deck.size.width * 0.80f / 70.0f,
                                               deck.size.height * 0.58f / (wall_facility_art::RUNE_TOWER_CORE_HEIGHT + 19.0f)});
                CHECK(wall_facility::fitScale(slot, Kind::RuneTower, screen.viewport, screen.wallTop) == doctest::Approx(legacy));
            }
    }

    TEST_CASE("slots only accept the facilities they can physically hold")
    {
        for (int slotIndex = 0; slotIndex < wall_facility::SLOT_COUNT; ++slotIndex)
        {
            const Slot slot = wall_facility::slotAt(slotIndex);
            CHECK(wall_facility::allows(slot, Kind::None));  // 清空永远允许
            const bool deck = wall_facility::info(slot).place == wall_facility::Place::Deck;
            CHECK(wall_facility::allows(slot, Kind::RuneTower) == deck);
            CHECK(wall_facility::allows(slot, Kind::RuneTowerReinforced) == deck);
            for (const Kind open : {Kind::Ballista, Kind::Cauldron, Kind::Brazier, Kind::Banner})
                CHECK(wall_facility::allows(slot, open));
        }
    }

    TEST_CASE("a placed facility never scales up and always fits the slot box")
    {
        for (const auto& screen : screens())
            for (int slotIndex = 0; slotIndex < wall_facility::SLOT_COUNT; ++slotIndex)
                for (int kindIndex = 1; kindIndex < wall_facility::KIND_COUNT; ++kindIndex)
                {
                    const Slot slot = wall_facility::slotAt(slotIndex);
                    const Kind kind = wall_facility::kindAt(kindIndex);
                    if (!wall_facility::allows(slot, kind)) continue;
                    INFO(wall_facility::info(slot).name << " / " << wall_facility::info(kind).name);
                    const float scale = wall_facility::fitScale(slot, kind, screen.viewport, screen.wallTop);
                    const auto box = wall_facility::box(slot, screen.viewport, screen.wallTop);
                    const auto& foot = wall_facility::info(kind);
                    CHECK(scale > 0.0f);
                    CHECK(scale <= 1.0f);
                    CHECK(foot.footWidth * scale <= box.size.width + 0.01f);
                    CHECK(foot.footHeight * scale <= box.size.height + 0.01f);
                }
    }

    TEST_CASE("walkway facilities stay clear of the bow station in the middle of the wall")
    {
        for (const auto& screen : screens())
        {
            if (screen.viewport.size.width < 540.0f) continue;
            const float centerX = screen.viewport.getMidX();
            for (const Slot slot : {Slot::WalkLeft, Slot::WalkRight})
                for (const Kind kind : {Kind::Ballista, Kind::Cauldron, Kind::Brazier, Kind::Banner})
                {
                    INFO(wall_facility::info(slot).name << " / " << wall_facility::info(kind).name << " in "
                                                        << screen.viewport.size.width);
                    const float anchorX = wall_facility::anchor(slot, screen.viewport, screen.wallTop).x;
                    const float halfFoot = wall_facility::info(kind).footWidth *
                                           wall_facility::fitScale(slot, kind, screen.viewport, screen.wallTop) * 0.5f;
                    CHECK(std::abs(anchorX - centerX) - halfFoot >= castle_wall_art::BOW_STATION_HALF_WIDTH);
                }
        }
    }

    TEST_CASE("the default dressing is valid, uses distinct slots and never touches a tower slot")
    {
        std::set<int> used;
        for (const auto& placement : wall_facility::defaultDressing())
        {
            CHECK(wall_facility::allows(placement.slot, placement.kind));
            CHECK(placement.kind != Kind::None);
            CHECK(wall_facility::info(placement.slot).place != wall_facility::Place::Deck);
            CHECK(used.insert(static_cast<int>(placement.slot)).second);
        }
        CHECK(used.size() == 4);
    }

    TEST_CASE("the showcase puts every facility kind on its own slot, and every slot is used once")
    {
        std::set<int> slots, kinds;
        for (const auto& placement : wall_facility::showcase())
        {
            CHECK(wall_facility::allows(placement.slot, placement.kind));
            CHECK(placement.kind != Kind::None);
            CHECK(slots.insert(static_cast<int>(placement.slot)).second);
            CHECK(kinds.insert(static_cast<int>(placement.kind)).second);
        }
        CHECK(static_cast<int>(slots.size()) == wall_facility::SLOT_COUNT);
        // 除“空”以外的每一种设施都出场，以后新增设施却忘了加进展台会在这里报错。
        CHECK(static_cast<int>(kinds.size()) == wall_facility::KIND_COUNT - 1);
    }

    TEST_CASE("kind and slot tables line up with their enums")
    {
        for (int index = 0; index < wall_facility::SLOT_COUNT; ++index)
            CHECK(static_cast<int>(wall_facility::info(wall_facility::slotAt(index)).slot) == index);
        for (int index = 0; index < wall_facility::KIND_COUNT; ++index)
            CHECK(static_cast<int>(wall_facility::info(wall_facility::kindAt(index)).kind) == index);
    }
}

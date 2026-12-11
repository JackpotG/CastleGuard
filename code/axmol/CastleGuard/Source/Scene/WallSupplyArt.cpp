#include "Scene/WallSupplyArt.h"

using namespace ax;

namespace wall_supply_art
{
namespace
{
// 图形范围：x 从 -44 到约 47（投影与散落的硬币），y 从约 -28（散落物）到 +16（箱盖）。
// 格子是长方形：横向半宽 50，纵向半高 31。
constexpr float CRATE_HALF_X = 50.0f;
constexpr float CRATE_HALF_Y = 31.0f;
}  // namespace

std::vector<IconSheet::Entry> sheetEntries()
{
    std::vector<IconSheet::Entry> result;
    for (const auto kind : {Kind::Coins, Kind::Crystals})
    {
        IconSheet::Entry entry;
        entry.frame = frameFor(kind);
        entry.half = CRATE_HALF_Y;
        entry.halfX = CRATE_HALF_X;
        entry.draw = [kind](DrawNode* node, const Color4F&) {
            drawOpenCrate(node, Rect(-DESIGN_WIDTH * 0.5f, -DESIGN_HEIGHT * 0.5f, DESIGN_WIDTH, DESIGN_HEIGHT), kind);
        };
        result.push_back(std::move(entry));
    }
    return result;
}
}  // namespace wall_supply_art

#include "Scene/BattlefieldArt.h"

using namespace ax;

namespace battlefield_art
{
namespace
{
// 烘焙格半宽（设计单位，含抗锯齿的余量）。树的投影偏向右下，范围最大：x 到 1.3r，y 到 -1.4r。
constexpr float TREE_HALF = 48.0f;
constexpr float ROCK_HALF = 14.0f;
constexpr float TUFT_HALF = 14.0f;  // 草丛只向上长，根部在格子中心，上半部分用得到
}  // namespace

std::vector<IconSheet::Entry> sheetEntries()
{
    std::vector<IconSheet::Entry> result;

    IconSheet::Entry tree;
    tree.frame = FRAME_TREE;
    tree.half = TREE_HALF;
    tree.reference = TREE_REFERENCE;
    tree.draw = [](DrawNode* node, const Color4F&) { drawTree(node, Vec2::ZERO, TREE_REFERENCE); };
    result.push_back(std::move(tree));

    IconSheet::Entry rock;
    rock.frame = FRAME_ROCK;
    rock.half = ROCK_HALF;
    rock.reference = ROCK_REFERENCE;
    rock.draw = [](DrawNode* node, const Color4F&) { drawRock(node, Vec2::ZERO, ROCK_REFERENCE); };
    result.push_back(std::move(rock));

    IconSheet::Entry tuft;
    tuft.frame = FRAME_TUFT;
    tuft.half = TUFT_HALF;
    tuft.reference = TUFT_REFERENCE;
    tuft.draw = [](DrawNode* node, const Color4F&) { drawTuft(node, Vec2::ZERO, TUFT_REFERENCE); };
    result.push_back(std::move(tuft));

    return result;
}
}  // namespace battlefield_art

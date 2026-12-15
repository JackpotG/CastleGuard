#include "Scene/GroundArt.h"

#include "Scene/BattlefieldArt.h"
#include "Scene/CastleWorldLayout.h"

using namespace ax;

namespace ground_art
{
float fieldHeight()
{
    return CITY_HEIGHT - castle_world_layout::obliqueWallTop(Size(WIDTH, CITY_HEIGHT));
}

std::vector<IconSheet::Entry> sheetEntries()
{
    const float depth = fieldHeight();
    IconSheet::Entry field;
    field.frame = FIELD;
    field.half = depth * 0.5f + 3;
    field.halfX = WIDTH * 0.5f + 3;
    field.pivot = Vec2(-WIDTH * 0.5f, -depth * 0.5f);
    field.bake = 1.0f;
    field.page = IconSheet::PAGE_GROUND;
    field.draw = [depth](DrawNode* node, const Color4F&) {
        const Vec2 low(-WIDTH * 0.5f, -depth * 0.5f);
        battlefield_art::drawGround(node, low, Size(WIDTH, depth), low.y);
    };

    // 雾的颜色只沿纵向变化，烘焙成一条横向可拉伸的渐变。
    IconSheet::Entry haze = field;
    haze.frame = HAZE;
    haze.halfX = HAZE_WIDTH * 0.5f + 5;
    haze.pivot.x = -HAZE_WIDTH * 0.5f;
    haze.draw = [depth](DrawNode* node, const Color4F&) {
        const Vec2 low(-HAZE_WIDTH * 0.5f - 2.0f, -depth * 0.5f);
        battlefield_art::drawHaze(node, low, Size(HAZE_WIDTH + 4.0f, depth), low.y);
    };
    return {field, haze};
}
}

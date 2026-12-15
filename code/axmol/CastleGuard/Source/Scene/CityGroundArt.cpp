#include "Scene/CityGroundArt.h"

#include "Scene/CityLayout.h"
#include "Scene/CastleWorldLayout.h"
#include "Scene/GroundArt.h"

using namespace ax;

namespace city_ground_art
{
namespace
{
constexpr float MARGIN = 3.0f;
constexpr int SEGMENTS = 64;  // 圆盘原稿用足够多的边，放大到广场尺寸也不显棱角

// 着色圆盘：烘焙成白色，显示时用颜色和透明度着色。
void drawFlat(DrawNode* node, const Rect& viewport)
{
    const float left = viewport.getMinX();
    const float bottom = viewport.getMinY();
    const float w = viewport.size.width;
    const float h = viewport.size.height;
    const float right = viewport.getMaxX();
    const float cityTop = viewport.getMaxY();
    const float centerX = left + w * 0.5f;
    const float wallBase = bottom + castle_world_layout::cityWallBase(viewport.size);

    // 平涂的部分：草地底色、两侧与门前的石带、南北向的主路、东西向的横路。
    node->drawSolidRect(Vec2(left, bottom), Vec2(right, cityTop), Color4F(0.40f, 0.51f, 0.38f, 1.0f));
    const float roadHalfW = w * 0.065f;
    const float sideWallW = w * 0.025f;
    const Color4F stone(0.43f, 0.46f, 0.46f, 1.0f);
    const Color4F road(0.60f, 0.59f, 0.49f, 1.0f);
    node->drawSolidRect(Vec2(left, bottom), Vec2(left + sideWallW, wallBase), stone);
    node->drawSolidRect(Vec2(right - sideWallW, bottom), Vec2(right, wallBase), stone);
    node->drawSolidRect(Vec2(left, bottom), Vec2(centerX - roadHalfW, bottom + h * 0.018f), stone);
    node->drawSolidRect(Vec2(centerX + roadHalfW, bottom), Vec2(right, bottom + h * 0.018f), stone);
    node->drawSolidRect(Vec2(centerX - roadHalfW, bottom), Vec2(centerX + roadHalfW, wallBase), road);
    node->drawSolidRect(Vec2(left + w * 0.08f, bottom + h * 0.45f), Vec2(right - w * 0.08f, bottom + h * 0.51f), road);
}

void drawDisc(DrawNode* node, const Color4F& tint)
{
    node->drawSolidCircle(Vec2::ZERO, DISC_REFERENCE, 0.0f, SEGMENTS, tint);
}
}  // namespace

std::vector<Disc> discs(const Rect& viewport)
{
    const float left = viewport.getMinX();
    const float bottom = viewport.getMinY();
    const float right = viewport.getMaxX();
    const float w = viewport.size.width;
    const float h = viewport.size.height;
    const float centerX = left + w * 0.5f;

    std::vector<Disc> result;
    const Vec2 plaza(centerX, bottom + h * 0.48f);
    result.push_back({plaza, w * 0.12f, Color4F(0.68f, 0.65f, 0.55f, 1.0f)});
    result.push_back({plaza, w * 0.043f, Color4F(0.30f, 0.48f, 0.51f, 1.0f)});
    result.push_back({plaza, w * 0.020f, Color4F(0.76f, 0.79f, 0.72f, 1.0f)});
    for (const float x : {left + w * 0.11f, right - w * 0.11f})
        for (const float y : {bottom + h * 0.09f, bottom + h * 0.50f, bottom + h * 0.79f})
        {
            result.push_back({Vec2(x, y), w * 0.035f, Color4F(0.18f, 0.36f, 0.29f, 1.0f)});
            result.push_back({Vec2(x - 4.0f, y + 5.0f), w * 0.025f, Color4F(0.31f, 0.50f, 0.34f, 1.0f)});
        }
    result.push_back({city_layout::futurePlotCenter(viewport), w * 0.028f, Color4F(0.25f, 0.43f, 0.32f, 1.0f)});
    return result;
}

std::vector<IconSheet::Entry> sheetEntries()
{
    IconSheet::Entry disc;
    disc.frame = FRAME_DISC;
    disc.half = DISC_REFERENCE + MARGIN;
    disc.reference = DISC_REFERENCE;
    disc.tinted = true;
    disc.draw = drawDisc;
    disc.page = IconSheet::PAGE_CITY;
    IconSheet::Entry flat;
    flat.frame = FRAME_FLAT;
    flat.halfX = ground_art::WIDTH * 0.5f + MARGIN;
    flat.half = ground_art::CITY_HEIGHT * 0.5f + MARGIN;
    flat.pivot = Vec2(-ground_art::WIDTH * 0.5f, -ground_art::CITY_HEIGHT * 0.5f);
    flat.bake = 0.75f;
    flat.page = IconSheet::PAGE_GROUND;
    flat.draw = [](DrawNode* node, const Color4F&) {
        drawFlat(node, Rect(-ground_art::WIDTH * 0.5f, -ground_art::CITY_HEIGHT * 0.5f,
                            ground_art::WIDTH, ground_art::CITY_HEIGHT));
    };
    return {disc, flat};
}
}  // namespace city_ground_art

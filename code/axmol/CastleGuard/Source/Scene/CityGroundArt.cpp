#include "Scene/CityGroundArt.h"

#include "Scene/CityLayout.h"

using namespace ax;

namespace city_ground_art
{
namespace
{
constexpr float MARGIN = 3.0f;
constexpr int SEGMENTS = 64;  // 圆盘原稿用足够多的边，放大到广场尺寸也不显棱角

// 着色圆盘：烘焙成白色，显示时用颜色和透明度着色。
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
    return {disc};
}
}  // namespace city_ground_art

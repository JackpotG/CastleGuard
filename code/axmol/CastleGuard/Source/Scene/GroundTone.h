#pragma once

#include "axmol.h"

// 战场地面的统一色调：整块荒野的颜色向暖灰靠拢。
// 地面本体和熔岩河岸里“泥土”类的颜色都过这一个函数，所以河岸不是另一套配色，而是同一片地面被烤过的样子。
// 热的颜色（岩浆、烧红的岩石）不过它：熔岩是画面里唯一高饱和的亮色。
namespace ground_tone
{
// 向暖灰靠拢的程度，0 为原色，1 为纯灰。
inline constexpr float DESATURATION = 0.45f;

inline ax::Color4F apply(ax::Color4F color)
{
    const float grey = color.r * 0.30f + color.g * 0.59f + color.b * 0.11f;
    const float keep = 1.0f - DESATURATION;
    color.r = color.r * keep + (grey + 0.012f) * DESATURATION;
    color.g = color.g * keep + grey * DESATURATION;
    color.b = color.b * keep + (grey - 0.012f) * DESATURATION;
    return color;
}
}  // namespace ground_tone

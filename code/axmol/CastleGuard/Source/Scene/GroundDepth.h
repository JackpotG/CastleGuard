#pragma once

#include <algorithm>

// 熔岩带里的“深度”约定：站在城墙上向城外看，越远的东西越小。
// 战场是斜俯视，没有真正的透视投影，所以只给一条最简单的规则：
// 深度 t 取 0（近墙一侧）到 1（远岸脚下），尺寸倍率从 1 线性缩到 farScale。
// 熔岩带只有一小段进深，真实比例下近远几乎看不出差别，所以缩得比远处的地面装饰更明显一些；
// 地面装饰（树、石头）的近大远小是在摆放表里手工排的倍率，不走这条规则。
namespace ground_depth
{
inline constexpr float BAND_FAR_SCALE = 0.60f;  // 熔岩带远岸一侧的元素缩到近墙一侧的多少

inline float scaleAt(float t, float farScale)
{
    return 1.0f - (1.0f - farScale) * std::clamp(t, 0.0f, 1.0f);
}

inline float bandScale(float t) { return scaleAt(t, BAND_FAR_SCALE); }
}  // namespace ground_depth

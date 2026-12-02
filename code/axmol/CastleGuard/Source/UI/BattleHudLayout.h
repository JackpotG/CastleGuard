#pragma once

#include "Scene/CastleWorldLayout.h"

#include <algorithm>

namespace battle_hud_layout
{
constexpr float METER_GAP = 8.0f;
constexpr float METER_HEIGHT = 16.0f;

inline float edge(const ax::Size& visibleSize)
{
    return std::min(24.0f, visibleSize.width * 0.045f);
}

inline float bandCenter(const ax::Size& visibleSize, bool oblique)
{
    const float parapetBottom = oblique
                                    ? castle_world_layout::obliqueWallTop(visibleSize) -
                                          castle_world_layout::platformDepth(visibleSize) -
                                          visibleSize.height * castle_world_layout::INNER_PARAPET_RATIO
                                    : 76.0f;
    return parapetBottom * 0.5f;
}

inline float meterWidth(const ax::Size& visibleSize)
{
    return std::min(180.0f, (visibleSize.width - edge(visibleSize) * 3.0f) * 0.5f);
}
}  // namespace battle_hud_layout

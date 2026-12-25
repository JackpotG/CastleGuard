#pragma once

#include "Scene/CastleWorldLayout.h"

#include <algorithm>

namespace battle_hud_layout
{
constexpr float METER_GAP = 8.0f;
constexpr float METER_HEIGHT = 20.0f;
constexpr float NUMBER_SCALE = 1.55f;

// 法术自上而下沿右手拇指可及范围排布。放大选中图标时仍在同一触区内。
inline ax::Rect skillSlot(const ax::Rect& viewport, int index, int count)
{
    const float scale = std::min(viewport.size.width / 720.f, viewport.size.height / 1280.f);
    const float center = viewport.getMinY() + viewport.size.height * .45f;
    const float cy = center + ((count - 1) * .5f - index) * 92.f * scale;
    return {viewport.getMaxX() - 94 * scale, cy - 40 * scale, 80 * scale, 80 * scale};
}

inline ax::Vec2 guidanceCenter(const ax::Rect& viewport)
{
    return {viewport.getMidX(), viewport.getMinY() + .68f * viewport.size.height};
}

// 左上徽记、两根状态条和中央关卡牌用同一套屏宽坐标。
inline float headerScale(const ax::Size& size)
{
    return std::min(size.width / 720.f, size.height / 980.f);
}

inline float meterLeft(const ax::Size& size) { return size.width * .5f - 294.f * headerScale(size); }
inline float meterWidth(const ax::Size& size) { return 154.f * headerScale(size); }
inline float meterCenter(const ax::Size& size) { return size.height - 51.f * headerScale(size); }

inline ax::Rect meter(const ax::Rect& viewport, bool mana)
{
    const float scale = headerScale(viewport.size);
    const float center = viewport.getMinY() + meterCenter(viewport.size);
    const float y = center + (mana ? -METER_HEIGHT - METER_GAP * .5f : METER_GAP * .5f) * scale;
    return {viewport.getMinX() + meterLeft(viewport.size), y, meterWidth(viewport.size), METER_HEIGHT * scale};
}
}  // namespace battle_hud_layout

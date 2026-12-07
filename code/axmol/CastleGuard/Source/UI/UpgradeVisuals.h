#pragma once

#include "Progression/ProgressionTypes.h"
#include "axmol.h"

namespace UpgradeVisuals
{
inline const ax::Color4F BRASS{0.68f, 0.55f, 0.32f, 1};
inline const ax::Color4B TEXT{239, 228, 200, 255};
inline const ax::Color4B MUTED{169, 177, 161, 255};
inline const ax::Color4B GREEN{151, 210, 169, 255};
inline const ax::Color4B WARNING{231, 171, 119, 255};

// 共用表现资源；成长数值和购买规则仍由 GameData / ProgressionModel 持有。
void drawFrame(ax::DrawNode* art, const ax::Rect& bounds, const ax::Color4F& fill);
void drawButton(ax::DrawNode* art, const ax::Size& size, bool enabled);
void drawIcon(ax::DrawNode* art, int id, bool skill, float radius, const ax::Color4F& color);
enum class StatusIcon { Lock, Check, Up };
void drawStatus(ax::DrawNode* art, StatusIcon icon, const ax::Vec2& center, float radius,
                const ax::Color4F& color);
void drawCurrency(ax::DrawNode* art, Currency currency, const ax::Vec2& center, float radius);
std::string valueText(const UpgradeDefinition& definition, int level);
}

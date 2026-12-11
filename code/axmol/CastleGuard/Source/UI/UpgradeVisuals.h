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

// 图集帧名。上面的 draw* 是矢量原稿，也是烘焙图集的来源；界面运行时显示这里命名的图集帧。
// 状态和货币图标的线宽固定，所以只烘焙下面列出的半径；界面新增半径时要先加进列表并重新导出图集。
inline constexpr int STATUS_RADII[] = {6, 7, 8};
inline constexpr int CURRENCY_RADII[] = {10, 11};
std::string iconFrame(int id, bool skill);
std::string statusFrame(StatusIcon icon, int radius);
std::string currencyFrame(Currency currency, int radius);
}

#pragma once

#include "Progression/ProgressionTypes.h"
#include "axmol.h"

class PanelArt;

namespace UpgradeVisuals
{
inline const ax::Color4F BRASS{0.68f, 0.55f, 0.32f, 1};
inline const ax::Color4B TEXT{239, 228, 200, 255};
inline const ax::Color4B MUTED{169, 177, 161, 255};
inline const ax::Color4B GREEN{151, 210, 169, 255};
inline const ax::Color4B WARNING{231, 171, 119, 255};

// 共用表现资源；成长数值和购买规则仍由 GameData / ProgressionModel 持有。
void drawFrame(PanelArt* art, const ax::Rect& bounds, const ax::Color4F& fill);
void drawButton(PanelArt* art, const ax::Size& size, bool enabled);
enum class StatusIcon { Lock, Check, Up };
void drawStatus(ax::DrawNode* art, StatusIcon icon, const ax::Vec2& center, float radius,
                const ax::Color4F& color);
void drawCurrency(ax::DrawNode* art, Currency currency, const ax::Vec2& center, float radius);
std::string valueText(const UpgradeDefinition& definition, int level);

// 成长、状态及货币的图集帧名。drawStatus 和 drawCurrency 提供烘焙原稿。
// 状态和货币图标的线宽固定，所以只烘焙下面列出的半径；界面新增半径时要先加进列表并重新导出图集。
inline constexpr int STATUS_RADII[] = {6, 7, 8};
inline constexpr float LOCK_BAKE_SCALE = 4.0f;  // 挂锁的烘焙倍率，见 IconSheet 登记
inline constexpr int CURRENCY_RADII[] = {10, 11};
std::string iconFrame(int id, bool skill);
std::string statusFrame(StatusIcon icon, int radius);
std::string currencyFrame(Currency currency, int radius);
}

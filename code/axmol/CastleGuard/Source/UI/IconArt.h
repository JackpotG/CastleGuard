#pragma once

#include "axmol.h"

// 固定尺寸图标的矢量原稿。每个函数以图标中心为原点，按界面里的实际大小绘制。
// 这些原稿保留旧样式并作为烘焙来源（见 IconSheet）；界面显示的是烘焙出的图集帧，不再直接调用它们。
namespace IconArt
{
// 三选一奖励
void drawChoiceCoins(ax::DrawNode* art);
void drawChoiceCrystals(ax::DrawNode* art);
void drawChoiceSupplies(ax::DrawNode* art);
void drawChoiceWallKit(ax::DrawNode* art);
void drawChoiceManaCharm(ax::DrawNode* art);

// 结算战果
void drawResultTarget(ax::DrawNode* art);
void drawResultCoin(ax::DrawNode* art);
void drawResultCrystal(ax::DrawNode* art);

// 界面按钮图案
void drawClose(ax::DrawNode* art);
void drawGear(ax::DrawNode* art);

// 金币拾取：飞向钱箱的金币和飘字旁的金币
void drawPickupCoin(ax::DrawNode* art);
void drawPickupPopupCoin(ax::DrawNode* art);
}

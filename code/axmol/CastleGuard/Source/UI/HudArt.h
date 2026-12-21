#pragma once

#include "UI/HudFrames.h"
#include "UI/IconSheet.h"
#include "axmol.h"

#include <vector>

// 战斗界面部件的矢量原稿：技能按钮的底盘、阵纹环、冷却刻度、锁角标，以及魔法塔的魔法弹。
// 这是它们唯一的图形来源：开发版导出器把它们烘焙进图集（Content/atlas/game-art.*），
// 运行时只显示图集精灵；图集缺失时 IconView 退回这里的矢量绘制。流程见 docs/18。
namespace HudArt
{
// 技能按钮的设计边长；阵纹环、刻度的几何都按它的比例确定。
inline constexpr float SKILL_BUTTON_SIZE = 52.0f;
inline constexpr float SKILL_RING_HALF = 26.0f;
inline constexpr float SKILL_INNER_RADIUS = SKILL_BUTTON_SIZE * 0.33f;
inline constexpr float SKILL_GLYPH_RADIUS = SKILL_BUTTON_SIZE * 0.32f;
// 冷却刻度环绕按钮中心的半径（刻度中点），旋转中心落在按钮中心。
inline constexpr float SKILL_TICK_ORBIT = SKILL_BUTTON_SIZE * 0.425f;

// 以图形中心为原点；tint 是着色帧的颜色（烘焙时为白色）。
void drawDisc(ax::DrawNode* art, float radius, const ax::Color4F& tint);
void drawSkillRing(ax::DrawNode* art, const ax::Color4F& tint);
void drawSkillTick(ax::DrawNode* art, const ax::Color4F& tint);  // 竖直向上，中心在刻度中点
void drawLockBadge(ax::DrawNode* art);
void drawMagicBolt(ax::DrawNode* art);  // 弹头在 (0, 0)，拖尾朝 -x

// 登记进图集的全部界面部件帧。IconSheet 在构建登记表时调用。
std::vector<IconSheet::Entry> sheetEntries();
}  // namespace HudArt

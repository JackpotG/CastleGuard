#pragma once

#include "Campaign/CampaignConfig.h"
#include "UI/IconSheet.h"
#include "axmol.h"

#include <vector>

// 战斗美术的矢量原稿：怪物、状态标记、弓箭、弹丸与特效部件。
// MonsterArt.cpp 负责怪物造型，BattleArt.cpp 负责其他部件与帧登记。
// 开发版导出器把它们烘焙进 Content/atlas/{monsters,monster-action,game-art}.*，运行时战斗对象只显示图集精灵。
// 改了任何绘制之后重新导出并提交图集，流程见 docs/18。
namespace BattleArt
{
// 怪物帧按这个体型半径烘焙；运行时按 bodyR / MONSTER_REFERENCE 缩放。
inline constexpr float MONSTER_REFERENCE = 16.0f;
// 状态标记当初是按 11 的体型半径设计的（见 drawSlowMark 等），烘焙时按参考半径等比放大。
inline constexpr float MARK_DESIGN_RADIUS = 11.0f;

// 立绘与战斗动作共用同一套原稿，动作页单独烘焙武器、关节与手持物。
std::vector<IconSheet::Entry> monsterParts();

// 以怪物身体中心为原点绘制；脚底在 (0, -r)。shielded 为带防护的造型，cracked 只用于受损的木盾。
void drawMonster(ax::DrawNode* art, MonsterType type, float r, bool shielded, bool cracked = false);
// 状态标记，同样以身体中心为原点，r 是体型半径。
void drawSlowMark(ax::DrawNode* art, float r);
void drawStunMark(ax::DrawNode* art, float r);
void drawWindupMark(ax::DrawNode* art, float r);
// 精英词缀标记，以身体中心为原点，r 是体型半径；None 什么也不画。
void drawAffixMark(ax::DrawNode* art, EliteAffix affix, float r);

// 弓以武器节点原点为基准绘制，箭以箭尾附近的旋转中心为原点，箭头朝 +x。
void drawBow(ax::DrawNode* art);
void drawArrow(ax::DrawNode* art);
void drawEnemyBolt(ax::DrawNode* art);
void drawFireball(ax::DrawNode* art);

// 特效部件，全部以图形中心为原点，白色（运行时着色）；雷电和箭雨落痕自带颜色。
void drawFxDisc(ax::DrawNode* art, float radius);
void drawFxRing(ax::DrawNode* art, float radius, float width);
void drawFxLightning(ax::DrawNode* art, float radius);  // 雷电的落点在 (0, 0)，向上延伸
void drawFxStreak(ax::DrawNode* art);                   // 箭雨落痕：底端在 (0, 0)，向上 120

// 圆环按半径分三档烘焙，运行时选最接近的一档再缩放，圆环的粗细随缩放略有变化。
inline constexpr float RING_SMALL_RADIUS = 32.0f;
inline constexpr float RING_MEDIUM_RADIUS = 64.0f;
inline constexpr float RING_LARGE_RADIUS = 110.0f;
const char* ringFrameFor(float radius);
// 该档圆环的烘焙半径，用于把圆环缩放到想要的半径。
float ringReferenceFor(float radius);

// 登记进图集的全部战斗帧。IconSheet 在构建登记表时调用。
std::vector<IconSheet::Entry> sheetEntries();
}  // namespace BattleArt

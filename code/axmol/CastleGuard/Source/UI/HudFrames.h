#pragma once

// 战斗界面部件在图集里的稳定帧名，格式“分类/名称”。只做命名，不依赖绘制或图集代码。
// 绘制方（HudArt）、显示方（SkillButtonView、CastleDefenseView、SkillHud 瞄准圈）和测试都从这里取名字。
namespace HudFrames
{
// 白色实心圆盘（参考半径 24）：技能按钮底盘、冷却遮罩、锁角标底、瞄准圈的填充都用它，运行时着色并缩放半径。
inline constexpr const char* DISC = "hud/disc";
// 技能按钮的阵纹环：外圈 + 淡色内圈 + 8 道刻度，白色烘焙，运行时按技能的符文色着色。
inline constexpr const char* SKILL_RING = "hud/skill-ring";
// 冷却倒计时的一道刻度：竖直向上，旋转中心在按钮中心（pivot 在格外），每道只需旋转一个角度。
inline constexpr const char* SKILL_TICK = "hud/skill-tick";
// 锁定角标：深色圆底 + 锁形，自带颜色，中心为原点。
inline constexpr const char* LOCK_BADGE = "hud/lock-badge";
// 城堡魔法塔的魔法弹：弹头在中心，拖尾朝 -x，自带颜色。
inline constexpr const char* MAGIC_BOLT = "hud/magic-bolt";
}  // namespace HudFrames

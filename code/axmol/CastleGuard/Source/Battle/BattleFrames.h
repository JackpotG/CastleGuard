#pragma once

#include "Campaign/CampaignConfig.h"

#include <string>

// 战斗美术在图集里的稳定帧名，格式“分类/名称”。只做命名，不依赖绘制或图集代码。
// 绘制方（BattleArt）、显示方（怪物池、弹丸池、特效池）和测试都从这里取名字。
namespace BattleFrames
{
// 护符、木盾、魔封各有未破/已破两帧，木盾另有受损帧。
inline constexpr const char* BUCKLER_CRACKED = "monster/buckler-cracked";
inline std::string monster(MonsterType type, bool shielded = false)
{
    std::string name = "monster/";
    name += monsterTypeId(type);
    if (shielded) name += "-shielded";
    return name;
}

// 怪物状态标记：叠在怪物身上，按状态显隐。
inline constexpr const char* MARK_SLOW = "monster/mark-slow";
inline constexpr const char* MARK_STUN = "monster/mark-stun";
inline constexpr const char* MARK_WINDUP = "monster/mark-windup";

// 精英词缀标记：叠在精英身上，一只精英最多一个。靠形状而不只靠颜色区分：
// 巨化＝粗外圈，迅捷＝身后拖影，再生＝绿十字，号令＝头顶战旗。None 没有标记。
inline std::string affixMark(EliteAffix affix)
{
    return std::string("monster/affix-") + std::string(eliteAffixId(affix));
}

inline constexpr const char* BOW = "weapon/bow";
inline constexpr const char* ARROW = "weapon/arrow";
inline constexpr const char* ENEMY_BOLT = "projectile/enemy-bolt";
inline constexpr const char* FIREBALL = "projectile/fireball";

// 特效部件：白色烘焙的圆盘与三档圆环（按半径选档），运行时着色、缩放、改透明度来播放动画。
inline constexpr const char* FX_DISC = "fx/disc";
inline constexpr const char* FX_RING_SMALL = "fx/ring-small";
inline constexpr const char* FX_RING_MEDIUM = "fx/ring-medium";
inline constexpr const char* FX_RING_LARGE = "fx/ring-large";
inline constexpr const char* FX_LIGHTNING = "fx/lightning";
inline constexpr const char* FX_STREAK = "fx/streak";
}  // namespace BattleFrames

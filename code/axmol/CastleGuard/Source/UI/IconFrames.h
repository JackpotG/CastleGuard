#pragma once

#include <string>

// 图标图集里的稳定帧名，格式“分类/名称”。只做命名，不依赖任何绘制或图集代码，
// 绘制方、导出器、显示方和测试都从这里取名字，避免各写各的字符串。
namespace IconFrames
{
inline std::string progression(const std::string& iconId) { return "progression/" + iconId; }

// 状态角标和货币的线宽不随半径缩放，所以每个用到的半径各烘焙一帧，帧名带 @半径。
inline std::string status(const char* name, int radius)
{
    return std::string("status/") + name + "@" + std::to_string(radius);
}
inline std::string currency(const char* name, int radius)
{
    return std::string("currency/") + name + "@" + std::to_string(radius);
}

// 三选一奖励图标
inline constexpr const char* CHOICE_COINS = "choice/coins";
inline constexpr const char* CHOICE_CRYSTALS = "choice/crystals";
inline constexpr const char* CHOICE_SUPPLIES = "choice/supplies";
inline constexpr const char* CHOICE_WALL_KIT = "choice/wall-kit";
inline constexpr const char* CHOICE_MANA_CHARM = "choice/mana-charm";

// 结算面板的战果图标
inline constexpr const char* RESULT_TARGET = "result/target";
inline constexpr const char* RESULT_COIN = "result/coin";
inline constexpr const char* RESULT_CRYSTAL = "result/crystal";

// 界面按钮图案
inline constexpr const char* UI_CLOSE = "ui/close";
inline constexpr const char* UI_GEAR = "ui/gear";

// 金币拾取
inline constexpr const char* PICKUP_COIN = "pickup/coin";
inline constexpr const char* PICKUP_POPUP_COIN = "pickup/popup-coin";
}  // namespace IconFrames

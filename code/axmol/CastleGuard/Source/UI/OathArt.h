#pragma once

#include "UI/IconSheet.h"

class IconView;
namespace oath_art
{
inline constexpr char GEM[] = "oath/gem";
inline constexpr char ARROW[] = "oath/arrow";
inline constexpr char FLIGHT[] = "oath/flight";
inline constexpr char NIMBUS[] = "oath/nimbus";
inline constexpr char CROWN[] = "oath/crown";
inline constexpr char SEAL[] = "oath/seal";
inline constexpr char GLOW[] = "oath/glow";
inline constexpr char WHEEL[] = "oath/wheel";
inline constexpr char BASE[] = "oath/base";
inline constexpr char WINCH[] = "oath/winch";
inline constexpr char DRIVE[] = "oath/drive";
inline constexpr char STAR[] = "oath/star";
inline constexpr char FEATHER[] = "oath/feather";
inline constexpr char BELL[] = "oath/bell";
inline constexpr char FAITH[] = "oath/faith";
inline constexpr char LAMP[] = "oath/lamp";
inline constexpr char CART[] = "oath/cart";
inline constexpr int POSES = 9;
inline std::string wing(int i) { return "oath/wing-" + std::to_string(i); }
inline std::string limb(int i) { return "oath/limb-" + std::to_string(i); }
inline std::string part(int i) { return "oath/part-" + std::to_string(i); }
void showIcon(IconView* icon, const std::string& frame, float radius);
std::vector<IconSheet::Entry> sheetEntries();
}

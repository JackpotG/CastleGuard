#pragma once

#include "UI/IconSheet.h"

namespace ground_art
{
inline constexpr float WIDTH = 720.0f;
inline constexpr float CITY_HEIGHT = 1280.0f;
inline constexpr char FIELD[] = "terrain/battlefield";
inline constexpr float HAZE_WIDTH = 16.0f;
inline constexpr char HAZE[] = "terrain/haze";

float fieldHeight();
std::vector<IconSheet::Entry> sheetEntries();
}

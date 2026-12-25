#pragma once

#include <array>

enum class CityStory { None, Bell, Prayer, Convoy };

struct CityStoryEntry
{
    CityStory kind;
    const char* title;
    const char* icon;
    const char* opening;
    const char* line;
    const char* detail;
};

inline constexpr std::array<CityStoryEntry, 3> CITY_STORIES{{
    {CityStory::Bell, "钟楼传令", "toll", "一声钟响，守钟匠接防。",
     "「弓是神明留下的。轮到我们把弦拉满了。」",
     "钟声传到城头，舱门滑开，凡人造的机架托起圣弓。"},
    {CityStory::Prayer, "万家祈愿", "vow", "万家灯火汇入泉心。",
     "「城中每点起一盏灯，弓上就多一缕光。」",
     "守城换来祈福的机会。去钟楼祈福、上供，唤醒神迹。"},
    {CityStory::Convoy, "战利品归程", "orders", "车队穿过城门，带回城外的战利品。",
     "「路上丢了些战利品，余下的够修好齿盘了。」",
     "重守所得要随车队运回王城。城外有伏兵，途中会遇劫。"},
}};

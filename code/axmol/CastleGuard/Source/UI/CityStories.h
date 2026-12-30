#pragma once

#include "UI/CityBowOrder.h"
#include "UI/CityTime.h"
#include <array>
#include <iterator>

enum class CityStory { None, Bell, Prayer, Convoy, Day, Twilight, Night };

constexpr CityStory greetingFor(CityTime period)
{
    if (period == CityTime::Day) return CityStory::Day;
    if (period == CityTime::Night) return CityStory::Night;
    return CityStory::Twilight;
}

constexpr CityStory welcomeAt(int hour) { return greetingFor(cityTimeAt(hour)); }

constexpr bool isWelcome(CityStory story)
{
    return story == CityStory::Day || story == CityStory::Twilight || story == CityStory::Night;
}

struct CityStoryEntry
{
    CityStory kind;
    const char* title;
    const char* icon;
    const char* caption;
    const char* note;
    const char* detail;
};

inline constexpr std::array<CityStoryEntry, 3> CITY_STORIES{{
    {CityStory::Bell, "钟楼传令", "toll", "钟声传到城头，守钟匠接过弓弦。",
     "神明留下了弓，守钟匠为它造了一双手。",
     "钟声传到城头，舱门滑开，凡人造的机架托起圣弓。"},
    {CityStory::Prayer, "万家祈愿", "vow", "万家灯火汇入泉心，圣弓又亮了一分。",
     "城中每点起一盏灯，弓上就多一缕光。",
     "守城换来祈福的机会。去钟楼祈福、上供，唤醒神迹。"},
    {CityStory::Convoy, "战利品归程", "orders", "车队穿过城门，带回城外的战利品。",
     "路上丢了些战利品，余下的够修好齿盘了。",
     "神明离城时，守军结队出城搜集。路上有伏兵，车队可能遇劫。"},
}};

// 每段演出只有一句字幕。开演时就确定交接内容，光球抵达后指令状态会改变。
struct CityCue
{
    const char* text;
    float start;
    const char* heading = "钟楼传令";
};

inline CityCue cityCue(CityStory story, bool replay, const CityBowOrder& order)
{
    if (story == CityStory::Day) return {"城门已开，恭迎神明归城", 1.12f, "城门卫队"};
    if (story == CityStory::Twilight) return {"钟声传遍王城，恭迎神明归来", 1.12f, "守钟人"};
    if (story == CityStory::Night) return {"神明归来，今夜我们与您一同守城", 1.12f, "守夜人"};
    if (story == CityStory::Bell && !replay)
    {
        constexpr const char* promotions[] = {
            "", "第一副木臂装好了，钟楼响了一声。", "青铜齿轮咬合，弓架转向了城外。",
            "精钢弓臂就位，弦声清如钟鸣。", "精密机芯合拢，齿盘与塔钟同时转动。",
            "魔导核心亮起，光沿着弓臂游走。", "圣铸机架落定，满城的钟一齐响了。"
        };
        const int tier = order.promotion();
        if (tier > 0 && tier < int(std::size(promotions))) return {promotions[tier], CityBowOrder::arrival};
        if (order.recalling()) return {"机架收起，圣弓回到你手中。", CityBowOrder::arrival};
    }
    if (story == CityStory::Convoy && !replay) return {"车队已进城，战利品已送入库房。", 3.65f, "车队归城"};
    for (const auto& entry : CITY_STORIES)
        if (entry.kind == story)
            return {entry.caption, story == CityStory::Bell ? CityBowOrder::arrival :
                                   story == CityStory::Prayer ? 2.12f : 3.65f, entry.title};
    return {"", 0, ""};
}

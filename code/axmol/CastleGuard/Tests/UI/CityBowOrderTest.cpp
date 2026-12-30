#include "UI/CityBowOrder.h"
#include "UI/CityStories.h"
#include <ostream>
#include <set>
#include <string_view>
#include "doctest/doctest.h"

TEST_SUITE("City bell orders")
{
    TEST_CASE("the visible tier and engagement follow the orb on both trips")
    {
        CityBowOrder order;
        order.reset(0, true);
        CHECK_FALSE(order.display().mounted);
        order.request(1, true);
        CHECK(order.pending());
        CHECK_FALSE(order.deliver(CityBowOrder::launch));
        CHECK_FALSE(order.deliver(CityBowOrder::arrival - .001f));
        CHECK_EQ(order.display().tier, 0);
        CHECK_FALSE(order.display().mounted);
        CHECK(order.deliver(CityBowOrder::arrival));
        CHECK(order.display().mounted);
        CHECK_FALSE(order.deliver(4));
        order.request(3, false);
        CHECK(order.recalling());
        CHECK_FALSE(order.deliver(.7f));
        CHECK_EQ(order.display().tier, 1);
        CHECK(order.display().mounted);
        CHECK(order.deliver(2));
        CHECK_FALSE(order.display().mounted);
        CHECK_EQ(order.display().tier, 3);
    }

    TEST_CASE("reversing a switch cancels the pending signal and reopening the city starts from the save")
    {
        CityBowOrder order;
        order.reset(2, true);
        order.request(2, false);
        CHECK_FALSE(order.deliver(.5f));
        order.request(2, true);
        CHECK_FALSE(order.pending());
        CHECK_FALSE(order.deliver(5));
        order.request(3, true);
        CHECK(order.pending());
        CHECK_EQ(order.display().tier, 2);
        order.reset(3, false);
        CHECK_FALSE(order.pending());
        CHECK_FALSE(order.display().mounted);
    }

    TEST_CASE("return holds the divine bow until the tower sends a different order")
    {
        CityBowOrder order;
        order.reset(3, true);
        order.welcome();
        CHECK_FALSE(order.display().mounted);
        CHECK_EQ(order.display().tier, 3);
        CHECK_FALSE(order.pending());
        CHECK_FALSE(order.deliver(60));
        order.leaveTower(3, true);
        REQUIRE(order.pending());
        CHECK_FALSE(order.deliver(CityBowOrder::arrival - .001f));
        CHECK_FALSE(order.display().mounted);
        REQUIRE(order.deliver(CityBowOrder::arrival));
        CHECK(order.display().mounted);
        order.leaveTower(3, true);
        CHECK_FALSE(order.pending());
        CHECK_FALSE(order.depart(3, true));
    }

    TEST_CASE("leaving the city reads the current command once without waiting for the bell")
    {
        CityBowOrder order;
        for (const int tier : {0, 3})
            for (const bool mounted : {false, true})
            {
                order.reset(tier, mounted);
                order.welcome();
                CHECK_FALSE(order.display().mounted);
                CHECK(order.depart(tier, mounted));
                CHECK_EQ(order.display().mounted, (tier > 0 && mounted));
                CHECK_FALSE(order.pending());
                CHECK_FALSE(order.depart(tier, mounted));
            }
        order.reset(3, false);
        order.welcome();
        order.leaveTower(3, false);
        CHECK_FALSE(order.pending());
        order.reset(3, true);
        order.welcome();
        order.request(3, false);
        CHECK_FALSE(order.pending());
        order.request(3, true);
        order.leaveTower(3, true);
        CHECK(order.deliver(CityBowOrder::arrival));
        CHECK(order.display().mounted);
    }

    TEST_CASE("city light and the welcome use the same hour including both twilights")
    {
        CHECK(cityTimeAt(4) == CityTime::Night);
        CHECK(cityTimeAt(5) == CityTime::Dawn);
        CHECK(cityTimeAt(7) == CityTime::Dawn);
        CHECK(cityTimeAt(8) == CityTime::Day);
        CHECK(cityTimeAt(16) == CityTime::Day);
        CHECK(cityTimeAt(17) == CityTime::Dusk);
        CHECK(cityTimeAt(19) == CityTime::Dusk);
        CHECK(cityTimeAt(20) == CityTime::Night);
        CityClock clock;
        const std::time_t now = 1700000000;
        for (auto period : {CityTime::Night, CityTime::Dawn, CityTime::Day, CityTime::Dusk})
        {
            clock.follow(period);
            clock.sample(now);
            CHECK(clock.period() == period);
            CHECK_FALSE(clock.sample(now + 1));
            CHECK(clock.period() == period);
        }
        clock.follow(std::nullopt);
        clock.sample(now);
        CHECK(clock.period() == cityTimeAt(std::localtime(&now)->tm_hour));
    }

    TEST_CASE("a quiet city has no caption and each ceremony has a single timed cue")
    {
        CityBowOrder order;
        order.reset(0, false);
        CHECK_FALSE(*cityCue(CityStory::None, false, order).text);
        for (int hour = 0; hour < 24; ++hour)
        {
            const auto story = welcomeAt(hour);
            CHECK(isWelcome(story));
            const auto cue = cityCue(story, false, order);
            CHECK(cue.start > 0);
            CHECK(*cue.heading != 0);
            CHECK(std::string_view(cue.text).find("「") == std::string_view::npos);
            CHECK(std::string_view(cue.text).find("神明") != std::string_view::npos);
        }
        CHECK(welcomeAt(4) == CityStory::Night);
        CHECK(welcomeAt(5) == CityStory::Twilight);
        CHECK(welcomeAt(8) == CityStory::Day);
        CHECK(welcomeAt(17) == CityStory::Twilight);
        CHECK(welcomeAt(20) == CityStory::Night);
        CHECK_FALSE(isWelcome(CityStory::Prayer));
        CHECK_FALSE(order.pending());
        std::set<std::string_view> lines;
        for (int tier = 1; tier <= 6; ++tier)
        {
            order.request(tier, false);
            const auto cue = cityCue(CityStory::Bell, false, order);
            CHECK(cue.start == CityBowOrder::arrival);
            CHECK(lines.insert(cue.text).second);
            CHECK(order.deliver(cue.start));
        }
        order.request(6, true);
        CHECK(lines.insert(cityCue(CityStory::Bell, false, order).text).second);
        REQUIRE(order.deliver(CityBowOrder::arrival));
        order.request(6, false);
        CHECK(lines.insert(cityCue(CityStory::Bell, false, order).text).second);
        for (const auto& entry : CITY_STORIES)
        {
            const auto cue = cityCue(entry.kind, true, order);
            CHECK(cue.start > 0);
            CHECK(std::string_view(cue.text) == entry.caption);
            CHECK(std::string_view(cue.text) != entry.note);
        }
    }
}

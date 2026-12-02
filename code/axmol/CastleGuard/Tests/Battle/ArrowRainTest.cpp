#include "Battle/ArrowRain.h"

#include "doctest/doctest.h"

TEST_CASE("ArrowRain schedules impacts and clears pending strikes")
{
    ArrowRain rain;
    const ax::Vec2 center(100.0f, 200.0f);
    rain.schedule(center);
    CHECK(rain.pendingCount() == 10);

    int impacts = 0;
    const auto onImpact = [&](const ax::Vec2& position) {
        CHECK((position - center).lengthSquared() <=
              ArrowRain::AREA_RADIUS * ArrowRain::AREA_RADIUS + 0.01f);
        ++impacts;
    };
    rain.update(0.01f, onImpact);
    CHECK(impacts == 1);
    rain.update(0.20f, onImpact);
    CHECK(impacts == 2);
    rain.update(2.0f, onImpact);
    CHECK(impacts == 10);
    CHECK(rain.pendingCount() == 0);

    rain.schedule(center);
    rain.clear();
    rain.update(2.0f, onImpact);
    CHECK(impacts == 10);
}

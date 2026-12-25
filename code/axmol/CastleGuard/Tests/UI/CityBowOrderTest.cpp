#include "UI/CityBowOrder.h"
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
}

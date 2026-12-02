#include "Battle/ContinuousFireGesture.h"

#include "doctest/doctest.h"

TEST_CASE("continuous fire tracks only its starting touch")
{
    ContinuousFireGesture gesture;
    CHECK(gesture.begin(7, ax::Vec2(10.0f, 20.0f)));
    CHECK_FALSE(gesture.begin(8, ax::Vec2(30.0f, 40.0f)));
    gesture.move(8, ax::Vec2(50.0f, 60.0f));
    CHECK_EQ(gesture.target().x, 10.0f);
    gesture.stop(8);
    CHECK(gesture.active());

    gesture.move(7, ax::Vec2(70.0f, 80.0f));
    CHECK_EQ(gesture.target().x, 70.0f);
    gesture.stop(7);
    CHECK_FALSE(gesture.active());
    CHECK(gesture.begin(8, ax::Vec2(30.0f, 40.0f)));
    gesture.stop();
    CHECK_FALSE(gesture.active());
}

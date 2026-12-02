#include "Battle/WaveDirector.h"

#include "doctest/doctest.h"

TEST_CASE("wave director preserves spawn and rest timing")
{
    WaveConfig wave;
    wave.restAfter = 0.3f;
    SpawnGroupConfig group;
    group.count = 2;
    group.interval = 0.5f;
    group.lane = 2;
    wave.groups.push_back(group);

    WaveDirector director;
    director.setWaves({wave});
    int began = 0;
    int spawned = 0;
    bool monstersActive = true;
    const auto begin = [&](size_t index) {
        ++began;
        director.begin(index, 4);
    };
    const auto spawn = [&](const WaveDirector::Spawn& item) {
        ++spawned;
        CHECK_EQ(item.lane, 2);
    };
    const auto active = [&]() { return monstersActive; };

    CHECK_FALSE(director.update(0.0f, 4, begin, spawn, active));
    CHECK_EQ(began, 1);
    CHECK_EQ(spawned, 0);
    CHECK_FALSE(director.update(0.0f, 4, begin, spawn, active));
    CHECK_EQ(spawned, 1);
    CHECK_FALSE(director.update(0.5f, 4, begin, spawn, active));
    CHECK_EQ(spawned, 2);
    CHECK_EQ(director.state(), WaveDirector::State::Spawning);

    monstersActive = false;
    CHECK_FALSE(director.update(0.0f, 4, begin, spawn, active));
    CHECK_EQ(director.state(), WaveDirector::State::Resting);
    CHECK_FALSE(director.update(0.2f, 4, begin, spawn, active));
    CHECK(director.update(0.11f, 4, begin, spawn, active));
    CHECK_EQ(director.state(), WaveDirector::State::AllClear);

    director.restart();
    CHECK_EQ(director.state(), WaveDirector::State::Idle);
    CHECK_FALSE(director.update(0.0f, 4, begin, spawn, active));
    CHECK_EQ(began, 2);
}

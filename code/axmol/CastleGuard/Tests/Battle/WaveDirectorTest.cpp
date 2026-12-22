#include "Battle/WaveDirector.h"

#include "doctest/doctest.h"

TEST_CASE("only the rest after the last wave counts as final")
{
    // 最后一波清场后的休整里玩家已无事可做；限时挑战据此停表，所以导演要能说出“现在是不是终局休整”。
    WaveConfig wave;
    wave.restAfter = 1.0f;
    SpawnGroupConfig group;
    group.count = 1;
    group.interval = 0.1f;
    group.lane = 0;
    wave.groups.push_back(group);

    WaveDirector director;
    director.setWaves({wave, wave});
    bool monstersActive = true;
    const auto begin = [&](size_t index) { director.begin(index, 4); };
    const auto spawn = [](const WaveDirector::Spawn&) {};
    const auto active = [&]() { return monstersActive; };
    const auto step = [&](float seconds) { return director.update(seconds, 4, begin, spawn, active); };

    CHECK_FALSE(director.inFinalRest());  // 还没开始
    step(0.0f);                           // 开始第一波
    step(0.0f);                           // 出怪，怪还活着
    CHECK_EQ(director.state(), WaveDirector::State::Spawning);
    CHECK_FALSE(director.inFinalRest());
    monstersActive = false;
    step(0.0f);  // 清场，进入休整
    CHECK_EQ(director.state(), WaveDirector::State::Resting);
    CHECK_EQ(director.index(), 0u);
    CHECK_FALSE(director.inFinalRest());  // 第一波后的休整还要继续打

    monstersActive = true;
    step(1.1f);  // 休整结束，进第二波
    CHECK_EQ(director.index(), 1u);
    step(0.0f);
    CHECK_EQ(director.state(), WaveDirector::State::Spawning);
    CHECK_FALSE(director.inFinalRest());  // 第二波正在打
    monstersActive = false;
    step(0.0f);
    CHECK_EQ(director.state(), WaveDirector::State::Resting);
    CHECK(director.inFinalRest());  // 最后一波后的休整
    CHECK(step(1.1f));
    CHECK_FALSE(director.inFinalRest());  // 已经通关，不再是休整
}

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

#include "Battle/BattleTutorial.h"
#include "Battle/ContinuousFireGesture.h"
#include "doctest/doctest.h"

TEST_CASE("tutorial waits for a spawn, tracks the same hold, resets on retry and does not leak after reset")
{
    BattleTutorial lesson;
    ContinuousFireGesture touch;
    std::vector<LevelConfig> levels(2);
    levels[0].id = "c1-01";
    levels[1].id = "c1-02";
    lesson.begin(levels, 0);
    CHECK_FALSE(*lesson.text());
    lesson.spawned(MonsterType::Normal, false);
    CHECK(*lesson.text());
    CHECK_FALSE(*lesson.tactic());
    touch.begin(7, ax::Vec2(0, 50));
    lesson.shot(touch.recordVolley());
    CHECK(*lesson.text());
    touch.stop();
    touch.begin(8, ax::Vec2(0, 50));
    lesson.shot(touch.recordVolley());
    CHECK(*lesson.text());
    lesson.shot(touch.recordVolley());
    CHECK_FALSE(*lesson.text());
    lesson.spawned(MonsterType::Normal, false);
    CHECK_FALSE(*lesson.text());
    lesson.begin(levels, 0);
    lesson.spawned(MonsterType::Normal, false);
    CHECK(*lesson.text());
    lesson = {};
    lesson.spawned(MonsterType::Normal, false);
    CHECK_FALSE(*lesson.text());
    lesson.begin(levels, 1);
    lesson.spawned(MonsterType::Normal, false);
    touch.move(8, ax::Vec2(15, 50));
    lesson.dragged(touch.dragDistance());
    CHECK(*lesson.text());
    touch.move(8, ax::Vec2(60, 50));
    lesson.dragged(touch.dragDistance());
    CHECK_FALSE(*lesson.text());
}

TEST_CASE("tactics use first encounter including mixed groups, time out, and do not carry into practice")
{
    BattleTutorial lesson;
    std::vector<LevelConfig> levels(2);
    SpawnGroupConfig group;
    group.types = {MonsterType::Fast, MonsterType::Ranged};
    levels[0].waves.push_back({"test", 1, {group}});
    lesson.begin(levels, 1);
    lesson.spawned(MonsterType::Fast, false);
    CHECK_FALSE(*lesson.text());
    lesson.spawned(MonsterType::Ghost, false);
    CHECK(*lesson.text());
    CHECK(*lesson.tactic());
    lesson.advance(5);
    CHECK_FALSE(*lesson.text());
    lesson.spawned(MonsterType::Ghost, false);
    CHECK_FALSE(*lesson.text());
    lesson.spawned(MonsterType::Fast, true);
    CHECK(*lesson.text());
    lesson = {};
    lesson.spawned(MonsterType::Boss, false);
    CHECK_FALSE(*lesson.text());
}

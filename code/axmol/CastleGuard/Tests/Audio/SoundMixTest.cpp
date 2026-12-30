#include "Audio/SoundMix.h"
#include "doctest/doctest.h"
#include <set>
#include <string_view>

using namespace sound;

TEST_CASE("Game audio follows the visible battlefield, not a defending machine behind the city")
{
    const auto city = mix(true, false, false, false, false);
    CHECK(city.score == Score::Citadel);
    CHECK_FALSE(city.fighting);
    for (const bool bossAlive : {false,true})
    {
        auto guard = mix(true, false, false, true, bossAlive);
        CHECK_FALSE(guard.fighting);
        CHECK(guard.score == city.score);
        CHECK(guard.gain == city.gain);
        for (const bool automatic : {false,true})
        {
            const auto battle = mix(false, false, false, automatic, bossAlive);
            CHECK(battle.fighting);
            CHECK(battle.score == (bossAlive ? Score::Crown : automatic ? Score::Sentries : Score::Vigil));
            const auto pause = mix(false, false, true, automatic, bossAlive);
            CHECK_FALSE(pause.fighting);
            CHECK(pause.score == battle.score);
            CHECK(pause.gain < battle.gain);
            const auto result = mix(false, true, false, automatic, bossAlive);
            CHECK_FALSE(result.fighting);
            CHECK(result.score == Score::Silent);
        }
    }
}

TEST_CASE("Every volley sounds exactly once, whatever the fire rate, and varies the same bow without combat RNG")
{
    BowVoice voices;
    CueLimiter limiter;
    const auto shot = voices.release(.48f, true);
    CHECK(std::string_view(shot.path) == "audio/divine-shot.wav");
    const auto machine = voices.release(.479f, false);
    CHECK(std::string_view(machine.path) == "audio/bow-ratchet.wav");
    CHECK(machine.gain < shot.gain);
    // 0.05 秒是战斗允许的最短射击间隔，连续发射也不能被混音器合并掉。
    std::set<std::string_view> takes;
    for (int i = 0; i < 12; ++i)
    {
        const auto rapid = voices.release(.05f, true);
        REQUIRE(rapid.path);
        CHECK(rapid.gain < shot.gain);
        CHECK(limiter.accept(rapid, i * .05));
        takes.insert(rapid.path);
    }
    CHECK(takes.size() == 3);
}

TEST_CASE("Simultaneous contacts are folded independently of shots, breaks and alarms")
{
    CueLimiter limiter;
    CHECK_FALSE(limiter.accept({}, 0));
    CHECK(limiter.accept(impact, 0));
    for (int i = 0; i < 100; ++i) CHECK_FALSE(limiter.accept(impact, 0));
    CHECK(limiter.accept(guard(true, true), 0));
    CHECK(limiter.accept(guard(false, true), 0));
    CHECK(limiter.accept(guard(false, false), 0));
    CHECK(limiter.accept(critical, 0));
    CHECK(limiter.accept(tower, 0));
    CHECK_FALSE(limiter.accept(tower, .08));
    CHECK(limiter.accept(impact, .1));
    CHECK(limiter.accept(tower, .14));
    CHECK(limiter.accept(sound::alarm, .14));
    CHECK_FALSE(limiter.accept(sound::alarm, .8));
}

TEST_CASE("Every spell, combat miracle and monster attack is mapped, including follow-up pulses")
{
    std::set<std::string_view> firsts;
    for (int i = 0; i < static_cast<int>(ResearchSpellId::Count); ++i)
    {
        auto id = static_cast<ResearchSpellId>(i);
        auto first = burst(id, 0);
        REQUIRE(first.path);
        firsts.insert(first.path);
        const auto repeat = burst(id, 1);
        CHECK(repeat.gain < first.gain);
        CHECK(std::string_view(repeat.path) == burst(static_cast<ResearchSpellId>(i%3), 0).path);
    }
    CHECK(firsts.size() == 9);
    CHECK_FALSE(burst(ResearchSpellId::None, 0).path);
    CHECK_FALSE(burst(ResearchSpellId::None, 1).path);
    CHECK_FALSE(burst(ResearchSpellId::Count, 1).path);
    using Effect = oath::Miracles::Effect;
    CHECK_FALSE(miracle(Effect::None));
    for (auto effect : {Effect::Slow,Effect::Pierce,Effect::Shield,Effect::Mark,Effect::Volley})
        CHECK(miracle(effect).has_value());
    CHECK_FALSE(attack(MonsterAction::None));
    for (int i = 0; i < int(MonsterAction::None); ++i)
        CHECK(attack(MonsterAction(i)).has_value());
}

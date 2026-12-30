#pragma once

#include "Audio/SoundMix.h"

namespace ax { class Scene; }

// 一个场景一个混音器。音乐只保留当前和正在退场的两轨，不把战斗时间当作播放时间。
class GameAudio
{
public:
    void init(ax::Scene* scene);
    ~GameAudio();
    void update(float dt, sound::View view);
    void interruptBattle();
    void play(sound::Cue cue);
    void battle(sound::Cue cue);
    void release(float interval, bool divine);

private:
    struct Track
    {
        sound::Score score = sound::Score::Silent;
        int id = -1;
        float gain = 0;
        void stop();
        void fade(float dt, float target);
    };
    struct Voice
    {
        int id = -1;
        float gain = 0;
        bool battle = false;
    };
    void start(sound::Cue cue, bool battle);
    void changeScore(sound::Score score);
    std::array<Voice, 12> _voices{};
    sound::CueLimiter _limiter;
    Track _current, _previous;
    sound::BowVoice _bow;
    double _time = 0, _duckUntil = 0, _retryAt = 0;
    bool _fighting = false;
};

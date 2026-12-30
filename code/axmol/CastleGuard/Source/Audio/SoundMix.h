#pragma once

#include "Audio/SoundCue.h"
#include "Battle/MonsterAttack.h"
#include "Battle/ResearchSpell.h"
#include "Oath/OathBattle.h"

#include <array>
#include <optional>

namespace sound
{
enum class Score { Citadel, Vigil, Sentries, Crown, Silent };
struct View
{
    Score score;
    bool fighting;
    float gain;
};
View mix(bool city, bool settled, bool paused, bool automatic, bool boss);
Cue burst(ResearchSpellId spell, int pulse);
std::optional<Cue> miracle(oath::Miracles::Effect effect);
std::optional<Cue> attack(MonsterAction action);

// 同帧的群伤、两塔齐发和成批入账各自合并。不同事件可同时发声。
class CueLimiter
{
public:
    bool accept(Cue cue, double now);
private:
    struct Slot { const char* path = nullptr; double until = 0; };
    std::array<Slot, 32> _slots{};
};

// 一次发射对应一声弦响。箭数不参与选音，也不按时间合并，射出几轮就响几声。
class BowVoice
{
public:
    Cue release(float interval, bool divine);
    static constexpr std::array<const char*, 8> clips{
        "audio/divine-shot.wav", "audio/divine-shot-2.wav", "audio/divine-shot-3.wav",
        "audio/divine-salvo.wav", "audio/divine-salvo-2.wav", "audio/divine-salvo-3.wav",
        "audio/bow-release.wav", "audio/bow-ratchet.wav"};
private:
    unsigned _take = 0;
};
}

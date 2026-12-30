#include "Audio/GameAudio.h"
#include "axmol.h"
#include "audio/AudioEngine.h"

#include <algorithm>

using ax::AudioEngine;

namespace
{
constexpr auto interfaceEvent = "cg.interfaceSound";
const char* music(sound::Score score)
{
    switch (score)
    {
    case sound::Score::Citadel: return "audio/citadel.ogg";
    case sound::Score::Vigil: return "audio/vigil.ogg";
    case sound::Score::Sentries: return "audio/sentries.ogg";
    case sound::Score::Crown: return "audio/crown.ogg";
    case sound::Score::Silent: return nullptr;
    }
    return nullptr;
}
}

void sound::interfaceCue(Cue cue)
{
    ax::Director::getInstance()->getEventDispatcher()->dispatchCustomEvent(interfaceEvent, &cue);
}

void GameAudio::init(ax::Scene* scene)
{
    scene->getEventDispatcher()->addEventListenerWithSceneGraphPriority(
        ax::EventListenerCustom::create(interfaceEvent, [this](ax::EventCustom* event) {
            play(*static_cast<sound::Cue*>(event->getUserData()));
        }), scene);
    for (const auto* path : sound::BowVoice::clips) AudioEngine::preload(path);
    for (auto cue : {sound::impact, sound::fall, sound::touch, sound::wall, sound::coin})
        AudioEngine::preload(cue.path);
}

GameAudio::~GameAudio()
{
    _current.stop();
    _previous.stop();
    for (auto& voice : _voices)
        if (voice.id >= 0) AudioEngine::stop(voice.id);
}

void GameAudio::Track::stop()
{
    if (id >= 0) AudioEngine::stop(id);
    *this = {};
}

void GameAudio::Track::fade(float dt, float target)
{
    if (id < 0 || gain == target) return;
    gain += std::clamp(target - gain, -dt * .74f, dt * .48f);
    if (gain <= 0 && target == 0) stop();
    else AudioEngine::setVolume(id, gain);
}

void GameAudio::changeScore(sound::Score score)
{
    if (_previous.score == score && _previous.id >= 0)
    {
        std::swap(_current, _previous);
        return;
    }
    if (score != sound::Score::Silent && _time < _retryAt) return;
    _previous.stop();
    _previous = _current;
    _current = {};
    if (const char* path = music(score))
    {
        const int id = AudioEngine::play2d(path, true, .001f);
        if (id < 0)
        {
            AXLOGW("[GameAudio] could not start score={}", path);
            _retryAt = _time + 5;
            return;
        }
        _current = {score, id, .001f};
        AXLOGI("[GameAudio] score={}", path);
    }
}

void GameAudio::update(float dt, sound::View view)
{
    dt = std::max(0.f, dt);
    _time += dt;
    if (_fighting && !view.fighting) interruptBattle();
    _fighting = view.fighting;
    if (_current.id >= 0 && AudioEngine::getState(_current.id) == AudioEngine::AudioState::ERROR)
    {
        AXLOGW("[GameAudio] lost score={}", music(_current.score));
        _current = {};
        _retryAt = _time + 5;
    }
    if (_current.score != view.score) changeScore(view.score);
    _previous.fade(dt, 0);
    _current.fade(dt, _time < _duckUntil ? .037f : view.gain);
}

void GameAudio::interruptBattle()
{
    for (auto& voice : _voices)
        if (voice.battle && voice.id >= 0)
        {
            AudioEngine::stop(voice.id);
            voice = {};
        }
    _bow = {};
    _fighting = false;
}

void GameAudio::play(sound::Cue cue) { start(cue, false); }
void GameAudio::battle(sound::Cue cue) { if (_fighting) start(cue, true); }

void GameAudio::release(float interval, bool divine)
{
    if (_fighting) start(_bow.release(interval, divine), true);
}

void GameAudio::start(sound::Cue cue, bool battle)
{
    if (!_limiter.accept(cue, _time)) return;
    auto* available = &_voices.front();
    for (auto& voice : _voices)
    {
        if (voice.id < 0 || AudioEngine::getState(voice.id) == AudioEngine::AudioState::ERROR)
        {
            voice = {};
            available = &voice;
            break;
        }
        if (voice.gain < available->gain) available = &voice;
    }
    if (available->id >= 0)
    {
        if (available->gain >= cue.gain) return;
        AudioEngine::stop(available->id);
    }
    const int id = AudioEngine::play2d(cue.path, false, cue.gain);
    *available = {id, cue.gain, battle};
    if (id < 0) AXLOGW("[GameAudio] could not start cue={}", cue.path);
    else if (cue.duck > 0)
    {
        _duckUntil = std::max(_duckUntil, _time + cue.duck);
        _current.fade(1.f, .037f);
        _previous.stop();
    }
}

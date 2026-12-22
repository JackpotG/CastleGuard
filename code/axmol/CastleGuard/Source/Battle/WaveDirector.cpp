#include "Battle/WaveDirector.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace
{
EliteAffix affixAt(const SpawnGroupConfig& group, int spawnIndex)
{
    return group.elite.covers(spawnIndex, group.count) ? group.elite.affix : EliteAffix::None;
}
}  // namespace

void WaveDirector::setWaves(std::vector<WaveConfig> waves)
{
    _waves = std::move(waves);
    restart();
}

void WaveDirector::clear()
{
    _waves.clear();
    restart();
}

void WaveDirector::restart()
{
    _waveIndex = 0;
    _state = State::Idle;
    _groups.clear();
    _restTimer = 0.0f;
}

void WaveDirector::begin(size_t index, int laneCount)
{
    _waveIndex = index;
    const auto& wave = _waves[index];
    _groups.assign(wave.groups.size(), GroupRuntime{});
    for (size_t i = 0; i < wave.groups.size(); ++i)
    {
        _groups[i].timer = -wave.groups[i].delay;
        if (wave.groups[i].pattern == SpawnPattern::Column)
            _groups[i].chosenLane = wave.groups[i].lane >= 0 ? wave.groups[i].lane % laneCount
                                                               : rand() % laneCount;
    }
    _state = State::Spawning;
}

bool WaveDirector::update(float delta, int laneCount,
                          const std::function<void(size_t)>& onBegin,
                          const std::function<void(const Spawn&)>& onSpawn,
                          const std::function<bool()>& hasActiveMonsters)
{
    if (_waves.empty()) return false;
    switch (_state)
    {
    case State::Idle:
        onBegin(0);
        break;
    case State::Spawning:
    {
        const auto& wave = _waves[_waveIndex];
        bool allSpawned = true;
        for (size_t i = 0; i < wave.groups.size(); ++i)
        {
            const auto& config = wave.groups[i];
            auto& runtime = _groups[i];
            if (runtime.spawned >= config.count) continue;
            runtime.timer += delta;
            if (runtime.timer >= 0.0f)
            {
                runtime.timer -= config.interval;
                const float speed = config.useConfiguredSpeed ? config.configuredSpeed : 0.0f;
                if (config.pattern == SpawnPattern::Row)
                {
                    const int batch = std::min(laneCount, config.count - runtime.spawned);
                    const int first = config.lane >= 0 ? config.lane : (laneCount - batch) / 2;
                    for (int n = 0; n < batch; ++n)
                        onSpawn({config.monsterTypeAt(static_cast<size_t>(runtime.spawned + n)),
                                 first + n, config.from, true, speed, affixAt(config, runtime.spawned + n)});
                    runtime.spawned += batch;
                }
                else
                {
                    const int lane = config.pattern == SpawnPattern::Column ? runtime.chosenLane : config.lane;
                    onSpawn({config.monsterTypeAt(static_cast<size_t>(runtime.spawned)), lane, config.from,
                             config.pattern == SpawnPattern::Column, speed, affixAt(config, runtime.spawned)});
                    ++runtime.spawned;
                }
            }
            if (runtime.spawned < config.count) allSpawned = false;
        }
        if (allSpawned && !hasActiveMonsters())
        {
            _state = State::Resting;
            _restTimer = wave.restAfter;
        }
        break;
    }
    case State::Resting:
        _restTimer -= delta;
        if (_restTimer <= 0.0f)
        {
            if (_waveIndex + 1 < _waves.size()) onBegin(_waveIndex + 1);
            else
            {
                _state = State::AllClear;
                return true;
            }
        }
        break;
    case State::AllClear:
        break;
    }
    return false;
}

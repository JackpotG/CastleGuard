#pragma once

#include "Campaign/CampaignConfig.h"

#include <functional>
#include <vector>

class WaveDirector
{
public:
    enum class State { Idle, Spawning, Resting, AllClear };
    struct Spawn
    {
        MonsterType type;
        int lane;
        std::string from;
        bool fixedLane;
        float speed;
        EliteAffix affix = EliteAffix::None;  // 本只怪是否为精英及其词缀（由组的 elite 配置决定）
    };

    void setWaves(std::vector<WaveConfig> waves);
    void clear();
    void restart();
    void begin(size_t index, int laneCount);
    bool update(float delta, int laneCount,
                const std::function<void(size_t)>& onBegin,
                const std::function<void(const Spawn&)>& onSpawn,
                const std::function<bool()>& hasActiveMonsters);

    const std::vector<WaveConfig>& waves() const { return _waves; }
    size_t index() const { return _waveIndex; }
    State state() const { return _state; }
    // 最后一波已清场、正在等通关宣布。这段时间玩家无事可做，限时挑战不应计入。
    bool inFinalRest() const { return _state == State::Resting && _waveIndex + 1 >= _waves.size(); }

private:
    struct GroupRuntime
    {
        int spawned = 0;
        float timer = 0.0f;
        int chosenLane = -1;
    };

    std::vector<WaveConfig> _waves;
    std::vector<GroupRuntime> _groups;
    size_t _waveIndex = 0;
    State _state = State::Idle;
    float _restTimer = 0.0f;
};

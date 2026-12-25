#pragma once

#include "Campaign/CampaignConfig.h"
#include <bitset>

// Only campaign progress is persistent. A retry gives the player another opportunity to practise.
class BattleTutorial
{
public:
    void begin(const std::vector<LevelConfig>& levels, size_t index);
    void spawned(MonsterType type, bool flank);
    void shot(bool continuation);
    void dragged(float distance);
    void advance(float delta);
    const char* openingNote() const { return _note; }
    const char* text() const { return _text; }

private:
    enum class Goal { Read, Hold, Drag };
    void show(const char* text, Goal goal = Goal::Read);
    void dismiss();
    std::bitset<static_cast<size_t>(MonsterType::Count)> _introduced;
    bool _flanksSeen = false;
    bool _enabled = false;
    int _lesson = 0;
    Goal _goal = Goal::Read;
    const char* _note = "";
    const char* _text = "";
    float _time = 0;
};

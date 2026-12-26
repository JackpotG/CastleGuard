#pragma once

#include "Campaign/CampaignConfig.h"
#include <bitset>

// 记录本次闯关的战法提示。分节教学的进度由 GuideProgress 保存。
class BattleTutorial
{
public:
    static constexpr float dragThreshold = 36.f;
    void begin(const std::vector<LevelConfig>& levels, size_t index);
    void spawned(MonsterType type, bool flank);
    void shot(bool continuation);
    void dragged(float distance);
    void advance(float delta);
    const char* text() const { return _text; }
    const char* tactic() const { return _goal == Goal::Read ? _text : ""; }

private:
    enum class Goal { Read, Hold, Drag };
    void show(const char* text, Goal goal = Goal::Read);
    void dismiss();
    std::bitset<static_cast<size_t>(MonsterType::Count)> _introduced;
    bool _flanksSeen = false;
    bool _enabled = false;
    int _lesson = 0;
    Goal _goal = Goal::Read;
    const char* _text = "";
    float _time = 0;
};

#pragma once

#include "Campaign/LevelModifiers.h"

// 一局里关卡专属挑战的进度。不依赖 Axmol：场景把“用了一次法术”“战斗过了几秒”
// “号令精英抵达城墙”这三类事实告诉它，它给出是否仍可达成与最终是否达成。
// 挑战是可选目标，不影响通关本身。
class ChallengeTracker
{
public:
    void begin(const ChallengeSpec& challenge);
    void advance(float seconds);
    void recordSpell();
    void recordCommanderAtWall();

    bool active() const { return _spec.active(); }
    const ChallengeSpec& spec() const { return _spec; }
    // 一旦违反条件立刻为真，之后不会恢复。
    bool failed() const;
    // 通关时是否达成：有挑战且没有违反。
    bool met() const { return active() && !failed(); }
    // 战斗中的进度文字用：法术已用次数、已用秒数、是否有号令精英抵达。
    int spellsCast() const { return _spells; }
    float elapsedSeconds() const { return _elapsed; }
    bool commanderReachedWall() const { return _commanderAtWall; }

private:
    ChallengeSpec _spec;
    int _spells = 0;
    float _elapsed = 0.0f;
    bool _commanderAtWall = false;
};

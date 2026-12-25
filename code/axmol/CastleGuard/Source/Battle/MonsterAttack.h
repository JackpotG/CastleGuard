#pragma once

#include "Campaign/CampaignConfig.h"

// 战斗动作由当前招式决定，尤其是首领，不能从“是否为首领”推断它用哪一招。
enum class MonsterAction
{
    Claw, TwinCut, Shoot, Axe, Seal, Detonate, WingBolt, Heal,
    Shear, Smash, Haunt, Summon, Brand, CrownVolley, None
};

struct AttackCue
{
    MonsterAction action = MonsterAction::None;
    float until = -1;  // 距出手的秒数，负值表示还未起手
    float since = -1;  // 距上一次出手的秒数，负值表示未出手
    float interval = 1;
    unsigned strikes = 0;
};

// 只管攻击时序，不移动角色、不生成伤害。攻速修正、暂停与控制由调用方统一传入。
class MonsterAttack
{
public:
    static MonsterAction actionFor(MonsterType type);
    static float windup(MonsterAction action, float interval);
    static constexpr int fanCount = 3;
    static constexpr float fanOffset(int i) { return (i - (fanCount - 1) * .5f) * 90.f; }

    void reset(MonsterType type, float interval);
    void arrive();
    void leaveRange();
    bool advance(float seconds);
    bool charging() const { return _remaining > 0; }
    bool airborne() const { return _action == MonsterAction::WingBolt || _action == MonsterAction::CrownVolley; }
    MonsterAction action() const { return _action; }
    AttackCue cue(float approachSeconds = -1) const;

private:
    MonsterAction _action = MonsterAction::None;
    float _interval = 1;
    float _elapsed = 0;
    float _remaining = 0;
    unsigned _strikes = 0;
    bool _inRange = false;
};

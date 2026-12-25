#include "Battle/MonsterAttack.h"

#include <algorithm>

MonsterAction MonsterAttack::actionFor(MonsterType type)
{
    switch (type)
    {
    case MonsterType::Normal:   return MonsterAction::Claw;
    case MonsterType::Fast:     return MonsterAction::TwinCut;
    case MonsterType::Ranged:   return MonsterAction::Shoot;
    case MonsterType::Buckler:  return MonsterAction::Axe;
    case MonsterType::Shield:   return MonsterAction::Seal;
    case MonsterType::Bomber:   return MonsterAction::Detonate;
    case MonsterType::Flyer:    return MonsterAction::WingBolt;
    case MonsterType::Healer:   return MonsterAction::Heal;
    case MonsterType::Splitter: return MonsterAction::Shear;
    case MonsterType::Rager:    return MonsterAction::Smash;
    case MonsterType::Ghost:    return MonsterAction::Haunt;
    case MonsterType::Summoner: return MonsterAction::Summon;
    case MonsterType::Aegis:    return MonsterAction::Brand;
    case MonsterType::Boss:     return MonsterAction::CrownVolley;
    case MonsterType::Count:    return MonsterAction::None;
    }
    return MonsterAction::None;
}

float MonsterAttack::windup(MonsterAction action, float interval)
{
    // 游荡怪有独立悬停。地面怪在间隔内蓄力，首击也必须进射程后才开始。
    float duration = .32f;
    switch (action)
    {
    case MonsterAction::WingBolt:    return .5f;
    case MonsterAction::CrownVolley: return 1.2f;
    case MonsterAction::Detonate:    return .55f; // 仅引信预警，触墙即爆
    case MonsterAction::TwinCut:     duration = .19f; break;
    case MonsterAction::Shoot:       duration = .55f; break;
    case MonsterAction::Summon:      duration = .80f; break;
    case MonsterAction::Heal:        duration = .65f; break;
    case MonsterAction::Smash:       duration = .45f; break;
    case MonsterAction::Axe:         duration = .40f; break;
    case MonsterAction::Haunt:       duration = .37f; break;
    case MonsterAction::Seal:        duration = .43f; break;
    default: break;
    }
    return std::min(duration, interval * .55f);
}

void MonsterAttack::reset(MonsterType type, float interval)
{
    _action = actionFor(type);
    _interval = std::max(.01f, interval);
    leaveRange();
}

void MonsterAttack::leaveRange()
{
    _inRange = false;
    _elapsed = _remaining = 0;
    _strikes = 0;
}

void MonsterAttack::arrive()
{
    // 飞行怪先游荡一轮，雾冠领主入场后开始第一次悬停。
    if (_inRange) return;
    _inRange = true;
    if (_action == MonsterAction::CrownVolley)
        _remaining = windup(_action, _interval);
    else if (airborne())
        _elapsed = 0;
    else
        _elapsed = _interval - windup(_action, _interval);
}

bool MonsterAttack::advance(float seconds)
{
    // 自爆由进入墙根的一次接触触发。被提前击杀不能补打。
    if (!_inRange || seconds <= 0 || _action == MonsterAction::None || _action == MonsterAction::Detonate) return false;
    if (charging())
    {
        _remaining = std::max(0.f, _remaining - seconds);
        if (charging()) return false;
        _elapsed = 0;
    }
    else
    {
        _elapsed += seconds;
        if (_elapsed < _interval) return false;
        if (airborne())
        {
            _elapsed = _interval;
            _remaining = windup(_action, _interval);
            return false;
        }
        _elapsed -= _interval;
    }
    ++_strikes;
    return true;
}

AttackCue MonsterAttack::cue(float approachSeconds) const
{
    float until = std::max(0.f, _interval - _elapsed);
    if (airborne()) until = charging() ? _remaining : -1.f;
    if (!_inRange) until = _action == MonsterAction::Detonate ? approachSeconds : -1.f;
    return {_action, until, _strikes ? _elapsed : -1.f, _interval, _strikes};
}

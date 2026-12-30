#include "Oath/OathBattle.h"

namespace oath
{
Miracles::Effect Miracles::invoke(const Faith& faith, MonsterInstanceId target, int wall, int maxWall, const OathTuning& t)
{
    if (!faith.hasCombatMiracle() || (_used && !_followUp)) return Effect::None;
    const int b = faith.selected;
    const int nodes = faith.tree[b];
    if (b == 2 && !target) return Effect::None;
    if (_followUp)
    {
        if (b == 0 && _slow > 0) _slow = 0;
        else if (b == 2 && _marked) _marked = 0;
        else return Effect::None;
        _followUp = false;
        return b == 0 ? Effect::Pierce : Effect::Volley;
    }
    _used = true;
    _followUp = (nodes & 8) && b != 1;
    switch (b)
    {
    case 0:
        _slow = t.slowSeconds * ((nodes & 2) ? 2 : 1);
        _scale = (nodes & 4) ? t.echoScale : t.slowScale;
        return Effect::Slow;
    case 1:
        _shield = std::max(1, maxWall / ((nodes & 2) ? t.enhancedDivisor : t.shieldDivisor));
        _heavy = nodes & 4;
        _lastStand = (nodes & 8) && t.crisis(wall, maxWall);
        return Effect::Shield;
    case 2:
        _marked = target;
        _markTime = t.markSeconds;
        _expose = nodes & 2;
        _transfer = nodes & 4;
        return Effect::Mark;
    default: return Effect::None;
    }
}
int Miracles::absorb(int damage, int hp)
{
    if (_heavy && damage > _shield) { _heavy = false; return 0; }
    const int absorbed = std::min(damage, _shield);
    _shield -= absorbed;
    damage -= absorbed;
    if (_lastStand && damage >= hp) { _lastStand = false; return hp - 1; }
    return damage;
}
void Miracles::killed(MonsterInstanceId id, MonsterInstanceId successor)
{
    if (!marked(id)) return;
    _marked = _transfer ? successor : 0;
    if (!_marked) _followUp = false;
}
void Miracles::advance(float dt)
{
    if (_slow > 0 && (_slow -= dt) <= 0) _followUp = false;
    if (_marked && (_markTime -= dt) <= 0) { _marked = 0; _followUp = false; }
}
}

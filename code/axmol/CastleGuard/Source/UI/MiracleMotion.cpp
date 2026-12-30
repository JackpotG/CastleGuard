#include "UI/MiracleMotion.h"

void MiracleMotion::play(Effect event, ax::Vec2 bow, ax::Vec2 focus, float direction,
                         const oath::OathTuning& tuning, const oath::Miracles& powers)
{
    if (event == Effect::None) return;
    *this = {};
    effect = event;
    origin = bow;
    center = focus;
    heading = direction;
    width = event == Effect::Pierce ? tuning.pierceMargin : tuning.volleyRadius;
    target = powers.markedId();
    slowDuration = slowLeft = powers.slowRemaining();
    shield = powers.shieldRemaining();
    heavy = powers.heavyReady();
    lastStand = powers.lastStandReady();
}

void MiracleMotion::hit(ax::Vec2 point)
{
    if ((effect == Effect::Pierce || effect == Effect::Volley) && hitCount < impacts.size())
        impacts[hitCount++] = point;
}

void MiracleMotion::block(std::optional<float> x)
{
    // 最后的救赎可能在普通屏障破碎后才挡下致命一击。
    effect = Effect::Shield;
    blockX = x;
    blockAge = 0;
    rescued = false;
}

void MiracleMotion::relayout(ax::Vec2 mount)
{
    // 重建战场回收所有敌人，不能将旧目标和触点带到下一波。屏障和止息不依赖敌人。
    if (effect != Effect::Slow && effect != Effect::Shield) *this = {};
    origin = mount;
    blockAge = blockLife;
    blockX.reset();
}

void MiracleMotion::advance(float dt, const oath::Miracles& powers, ax::Vec2 focus, float radius)
{
    age += dt;
    switch (effect)
    {
    case Effect::Slow:
        slowLeft = powers.slowRemaining();
        if (slowLeft <= 0) effect = Effect::None;
        break;
    case Effect::Shield:
        blockAge = std::min(blockAge + dt, blockLife);
        shield = powers.shieldRemaining();
        heavy = powers.heavyReady();
        if (lastStand && !powers.lastStandReady()) rescued = true;
        lastStand = powers.lastStandReady();
        if (!shield && !heavy && !lastStand && blockAge >= blockLife) effect = Effect::None;
        break;
    case Effect::Mark:
        if (!powers.markedId() || radius <= 0)
        {
            effect = Effect::None;
            break;
        }
        transferAge = std::min(transferLife, transferAge + dt);
        if (target != powers.markedId())
        {
            previous = center;
            target = powers.markedId();
            transferAge = 0;
        }
        center = focus;
        targetRadius = radius;
        break;
    case Effect::Pierce:
    case Effect::Volley:
        if (age >= strikeLife) effect = Effect::None;
        break;
    case Effect::None: break;
    }
}

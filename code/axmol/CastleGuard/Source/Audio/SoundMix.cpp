#include "Audio/SoundMix.h"
#include <algorithm>
#include <string_view>

namespace sound
{
View mix(bool city, bool settled, bool paused, bool automatic, bool bossAlive)
{
    if (city) return {Score::Citadel, false, paused ? .15f : .31f};
    if (settled) return {Score::Silent, false, 0};
    const auto score = bossAlive ? Score::Crown : automatic ? Score::Sentries : Score::Vigil;
    return {score, !paused, paused ? .067f : .235f};
}

bool CueLimiter::accept(Cue cue, double now)
{
    if (!cue.path) return false;
    if (cue.gap <= 0) return true;
    auto* earliest = &_slots.front();
    for (auto& slot : _slots)
    {
        if (slot.path && slot.until > now && slot.path == std::string_view(cue.path)) return false;
        if (slot.until < earliest->until) earliest = &slot;
    }
    *earliest = {cue.path, now + cue.gap};
    return true;
}

Cue BowVoice::release(float interval, bool divine)
{
    const bool rapid = interval < .48f;
    const unsigned index = divine ? (rapid ? 3 : 0) + (_take++ % 3) : (rapid ? 7 : 6);
    const float strength = rapid ? std::clamp(.38f + .48f * interval, .39f, .60f) : .68f;
    return {clips[index], strength * (divine ? 1.f : .78f), 0};
}

Cue burst(ResearchSpellId spell, int pulse)
{
    if (spell < ResearchSpellId::Fireball || spell >= ResearchSpellId::Count) return {};
    // 同一场风暴只展开一次。后续波次跟随真实段号，避免多个长尾堆积。
    if (pulse > 0)
    {
        const auto element = researchSpellElement(spell);
        auto follow = element == SpellElement::Fire ? fireball : element == SpellElement::Ice ? spike : strike;
        follow.gain *= .79f;
        return follow;
    }
    switch (spell)
    {
    case ResearchSpellId::Fireball: return fireball;
    case ResearchSpellId::GlacialSpike: return spike;
    case ResearchSpellId::LightningStrike: return strike;
    case ResearchSpellId::Meteor: return meteor;
    case ResearchSpellId::FrostNova: return nova;
    case ResearchSpellId::ThunderStorm: return storm;
    case ResearchSpellId::Armageddon: return armageddon;
    case ResearchSpellId::IceAge: return iceAge;
    case ResearchSpellId::Ragnarok: return ragnarok;
    default: return {};
    }
}

std::optional<Cue> miracle(oath::Miracles::Effect effect)
{
    using Effect = oath::Miracles::Effect;
    switch (effect)
    {
    case Effect::Slow: return slow;
    case Effect::Pierce: return pierce;
    case Effect::Shield: return shield;
    case Effect::Mark: return mark;
    case Effect::Volley: return volley;
    case Effect::None: return std::nullopt;
    }
    return std::nullopt;
}

std::optional<Cue> attack(MonsterAction action)
{
    switch (action)
    {
    case MonsterAction::CrownVolley: return crown;
    case MonsterAction::Shoot:
    case MonsterAction::WingBolt: return bolt;
    case MonsterAction::Heal: return heal;
    case MonsterAction::Summon: return summon;
    case MonsterAction::Detonate: return blast;
    case MonsterAction::Haunt:
    case MonsterAction::Brand:
    case MonsterAction::Seal: return seal;
    case MonsterAction::None: return std::nullopt;
    default: return claw;
    }
}
}

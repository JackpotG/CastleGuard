#include "UI/SpellMotion.h"
#include "UI/JudgmentMotion.h"

#include <algorithm>
#include <cassert>
#include <cmath>

using namespace ax;

namespace
{
using Id = ResearchSpellId;
using Plane = SpellMotion::Plane;
using Pose = SpellMotion::Pose;
constexpr float tau = 6.2831853f;
constexpr int fallCount = 6;
constexpr uint32_t gold = 0xffb237, frostBlue = 0x7cfaff, violet = 0xc7a5ff;

float ramp(float u) { return std::clamp(u, 0.f, 1.f); }
float ease(float u) { const float v = 1 - ramp(u); return 1 - v*v*v; }
Vec2 spoke(float angle) { return {std::sin(angle), std::cos(angle)}; }

void debris(Pose& pose, Vec2 point, float age, float extent, bool ice, int phase)
{
    // 碎片沿受力方向散开再下坠，落地前收光。序列固定，不使用战斗随机数。
    for (int i = 0; i < 13; ++i)
    {
        const float t = ramp(age / (.32f + .07f*(i%4)));
        const float angle = i * 2.4f + phase * .71f;
        const float size = (.19f + .08f*(i%4)) * (1 - t*t);
        const float radius = extent * (.48f + .12f*(i%5)) * (1 - (1-t)*(1-t));
        const auto pos = point + spoke(angle) * radius + Vec2(0, extent*(1.2f*t - 1.55f*t*t));
        pose.add(ice ? "spell-shard" : "spell-cinder", pos, size, size, angle + 5*t, 1-t*t);
        if (i%3 == 0)
            pose.add("spell-glint", pos, size, size, angle, 1-t, ice ? frostBlue : gold);
    }
}

void flare(Pose& pose, Vec2 p, float age, float size, uint32_t tint)
{
    const float k = 1 - ramp(age/.24f);
    pose.add("spell-aura", p, size*1.7f, size*1.5f, 0, .8f*k, tint);
    pose.add("spell-glint", p, size*(2-k), size*k, age*2, k);
}

void landing(Pose& pose, Vec2 pos, float age, float scale, float angle, int tongues)
{
    const float t = ramp(age/.54f);
    const float rise = ease(t*3);
    pose.add("spell-fissure", pos, scale*(.5f+.5f*rise), scale*(.41f+.37f*rise),
             angle, 1-t*t, 0xffffff, Plane::Ground);
    for (int i = 0; i < tongues; ++i)
    {
        const float a = i*tau/tongues + angle;
        const float size = scale*(.68f+.12f*(i%4));
        const auto base = pos + spoke(a) * (scale*(7+30*ease(t*1.7f)));
        pose.add("spell-flame", base, size*(.4f+rise)*(.98f-t*.7f),
                 size*(.25f+rise)*(1-t*t), a-.6f*t, 1-t*t);
    }
    flare(pose, pos, age, scale*1.6f, gold);
}

void rock(Pose& pose, Vec2 from, Vec2 to, float progress, float scale)
{
    const auto pos = from + (to-from) * (.3f*progress+.7f*progress*progress);
    const auto angle = std::atan2(from.x-to.x, from.y-to.y);
    pose.add("spell-comet", pos, scale, scale*(.8f+progress), angle);
    pose.add("spell-meteor", pos, scale, scale, 3*progress+angle);
}
}  // namespace

void SpellMotion::Pose::add(const char* key, Vec2 pos, float sx, float sy, float angle,
                            float opacity, uint32_t tint, Plane plane)
{
    if (opacity <= .003f || std::abs(sx) < .001f || std::abs(sy) < .001f) return;
    assert(count < layers.size());
    if (count < layers.size())
        layers[count++] = {key, pos, sx, sy, angle, std::min(1.f, opacity), tint, plane};
}

SpellMotion::SpellMotion(const SpellBurst& burst, const Rect& field, uint32_t skySeed)
    : _burst(burst), _field(field), _point(burst.position.x, burst.position.y), _skySeed(skySeed)
{
    switch (researchSpellElement(burst.id))
    {
    case SpellElement::Fire: _tint = 0xff8121; break;
    case SpellElement::Ice: _tint = 0x43f5ff; break;
    case SpellElement::Lightning: _tint = 0xbb87ff; break;
    }
}

bool SpellMotion::judgment() const
{
    return researchSpellTier(_burst.id) == 3 && fieldWide();
}

float SpellMotion::duration() const
{
    return _burst.id == Id::IceAge && judgment() ? JudgmentMotion::iceLife : lifetime;
}

bool SpellMotion::fieldWide() const
{
    for (float x : {_field.getMinX(), _field.getMaxX()})
        for (float y : {_field.getMinY(), _field.getMaxY()})
            if (!_burst.covers({x,y})) return false;
    return true;
}

// 全场效果以中路和两翼作落点，每段交错。局部配表永远以实际触点为中心。
Vec2 SpellMotion::focus(int i) const
{
    const bool flip = (_burst.pulse%2 == 1) != (i%2 == 1);
    const float x = i/2 == 1 ? .32f : .22f;
    return {_field.getMinX()+_field.size.width*(flip ? x : 1-x),
            _field.getMinY()+_field.size.height*(.135f + .314f*(i/2) + (flip ? .065f : 0))};
}

void SpellMotion::boundary(Pose& out, float opacity, float angle) const
{
    if (!fieldWide())
    {
        const float s = _burst.stats.radius / 100;
        out.add("spell-rim", _point, s, s, 0, opacity, _tint, Plane::Ground);
        out.add("spell-dial", _point, s, s, angle, .83f*opacity, 0xfff9ce, Plane::Ground);
        return;
    }
    for (int i = 0; i < fallCount; ++i)
    {
        const auto p = focus(i);
        out.add("spell-aura", p, 3.8f, 4, 0, opacity*.45f, _tint, Plane::Ground);
        out.add("spell-dial", p, .61f, .61f, angle, opacity*.73f, _tint, Plane::Ground);
    }
}

void SpellMotion::aim(Pose& out, float age) const
{
    if (judgment()) JudgmentMotion(_burst, _field, _skySeed).aim(out, age);
    else boundary(out, .98f, age*.7f);
    out.add("spell-aura", _point, 1, 1, 0, .75f, _tint);
    out.add("spell-glint", _point, .45f, .45f, -.45f*age);
}

void SpellMotion::prepare(Pose& out, Vec2 origin, float remaining) const
{
    const float window = _burst.pulse ? _burst.stats.pulseInterval : _burst.stats.castDelay;
    if (window <= 0 || remaining <= 0) return;
    if (judgment()) return JudgmentMotion(_burst, _field, _skySeed).prepare(out, remaining, window);
    const float t = ramp(1-remaining/window);
    boundary(out, .48f + .35f*t, t*.9f);
    if (researchSpellElement(_burst.id) != SpellElement::Fire)
    {
        // 连续雷暴的下一次接地点只蓄光，不提前落雷。
        out.add("spell-aura", _point, 1.5f-t, 1.5f-t, 0, t*t*.8f, _tint);
        return;
    }
    if (_burst.id == Id::Fireball)
    {
        const float lift = std::min(120.f, (_point-origin).length()*.28f);
        const auto pos = origin + (_point-origin)*t + Vec2(0,4*lift*t*(1-t));
        const auto back = origin-_point-Vec2(0,4*lift*(1-2*t));
        const float angle = std::atan2(back.x, back.y);
        out.add("spell-comet", pos, .74f, .91f*ease(t*3), angle, 1, 0xffffff, Plane::Flight);
        out.add("spell-orb", pos, 1, 1, t*6, 1, 0xffffff, Plane::Flight);
        return;
    }
    const bool shower = fieldWide();
    for (int i = 0; i < (shower ? fallCount : 1); ++i)
    {
        const Vec2 p = shower ? focus(i) : _point;
        const float side = (i+_burst.pulse)%2 ? -1 : 1;
        const float span = shower ? 420.f : 520.f;
        const float f = ramp(1-remaining/std::min(window, .42f));
        if (f > 0) rock(out, p + Vec2(side*span*.46f,span), p, f, shower ? .96f : 1.48f);
    }
}

void SpellMotion::fire(Pose& out, float age) const
{
    if (fieldWide())
    {
        for (int i = 0; i < fallCount; ++i)
            landing(out, focus(i), age, .98f, i*.7f+_burst.pulse, 6);
    }
    else
    {
        const bool rock = _burst.id != Id::Fireball;
        const float scale = std::min(1.5f, _burst.stats.radius / 100);
        landing(out, _point, age, scale, _burst.pulse*.9f, rock ? 11 : 7);
        if (rock)
        {
            const float t = ramp(age/.4f);
            for (int i = 0; i < 6; ++i)
            {
                const float a = i*tau/6 + _burst.pulse;
                out.add("spell-meteor", _point + spoke(a)*(scale*76*ease(t)) + Vec2(0,125*t-180*t*t),
                        .25f*(1-t), .37f*(1-t), a+5*t, 1-t);
            }
        }
    }
    debris(out, _point, age, std::min(_burst.stats.radius,150.f), false, _burst.pulse);
}

void SpellMotion::frost(Pose& out, float age) const
{
    const float t = age/lifetime;
    const float lift = ease(age/.14f);
    const float melt = 1 - ease((t-.59f)/.5f);
    const bool spike = _burst.id == Id::GlacialSpike;
    const bool global = fieldWide();
    const float r = std::min(_burst.stats.radius, 184.f);
    const float size = r/100;
    out.add("spell-frost", _point, size, size, 0, 1-t*t, 0xffffff, Plane::Ground);
    if (spike)
    {
        for (int i : {-1, 1, 0})
        {
            const float height = (i ? .78f : 1.28f)*size;
            const float h = ease((age - (i ? .032f : 0))/.145f);
            out.add("spell-ice", _point+Vec2(i*19,-14), height*(.3f+.7f*h),
                    height*(.25f+.75f*h)*melt, i*.59f, melt);
        }
    }
    else
    {
        const float surge = ease(age/.24f);
        out.add("spell-flake", _point, size*(.45f+.55f*surge), size*(.45f+.55f*surge),
                .7f*surge, 1-t*t, 0xffffff, Plane::Ground);
        for (int i = 0; i < 12; ++i)
        {
            const float a = i*tau/12 + .7f*surge;
            const float s = size * (i%2 ? .32f : .56f);
            out.add("spell-ice", _point + spoke(a)*(r*(.1f+.23f*surge)), s*melt,
                    s*(.15f+.85f*lift), a, melt);
        }
    }
    if (global)
    {
        for (int i = 0; i < fallCount; ++i)
        {
            auto p = focus(i);
            const float sign = p.x > _field.getMidX() ? 1 : -1;
            const float grow = ease((age-.023f*(i/2))/.155f);
            out.add("spell-frost", p, 2, 1.9f, i, .68f*(1-t*t), 0xffffff, Plane::Ground);
            p.x = _field.getMidX() + sign * .475f * _field.size.width;
            for (int j : {-1, 0, 1})
                out.add("spell-ice", p+Vec2(0,j*50), 1.4f*melt,
                        (j ? .93f : 1.48f)*grow, sign*(-1.1f+j*.52f), melt);
            out.add("spell-flake", focus(i), .66f*grow, .66f*grow, i+t, .8f*(1-t));
        }
    }
    flare(out, _point, age, 1.4f, frostBlue);
    debris(out, _point, age, r, true, 0);
}

void SpellMotion::thunder(Pose& out, float age) const
{
    const bool storm = _burst.id != Id::LightningStrike;
    const bool global = fieldWide();
    const float discharge = 1-ramp(age/.275f);
    const float t = ramp(age/.46f);
    const float r = std::min(_burst.stats.radius, 170.f);
    constexpr const char* bolts[] = {"spell-bolt0","spell-bolt1","spell-bolt2"};
    const int count = global ? fallCount : storm ? 3 : 1;
    for (int i = 0; i < count; ++i)
    {
        const float shift = i == 0 ? 0 : i == 1 ? -.52f : .52f;
        const Vec2 p = global ? focus(i) : _point + Vec2(shift*r, -std::abs(shift)*r*.42f);
        const int pattern = (i+_burst.pulse)%3;
        const float size = global ? .97f : i == 0 ? 1.25f : .68f;
        const float lean = global ? ((i+_burst.pulse)%2 ? .27f : -.27f) : shift*.4f;
        const float height = std::min(1.9f, (_field.getMaxY()-p.y+130)/420.f);
        out.add(bolts[pattern], p, size*(.37f+.63f*discharge), height,
                lean, discharge*1.75f);
        if (global)
            out.add("spell-arc", p, .69f+.41f*t, .56f+.32f*t, -t*1.2f, (1-t)*(1-t));
        flare(out, p, age, size, violet);
    }
    const float s = r*(.26f+.74f*ease(t*1.85f))/100;
    out.add("spell-arc", _point, s, s, .63f*t+_burst.pulse, 1-t*t);
    for (int i = 0; i < (storm ? 9 : 5); ++i)
    {
        const float a = tau*i/(storm ? 9 : 5) + .3f + _burst.pulse;
        out.add("spell-surge", _point + spoke(a)*r*(.08f+.52f*ease(t)), .36f*(1-t),
                (.22f+.19f*(i%2))*(1-t*t), a, 1-t);
    }
}

void SpellMotion::impact(Pose& out, float age) const
{
    if (age < 0 || age >= duration()) return;
    if (judgment()) return JudgmentMotion(_burst, _field, _skySeed).impact(out, age);
    boundary(out, 1-ramp(age/.25f), .9f+age);
    switch (researchSpellElement(_burst.id))
    {
    case SpellElement::Fire: fire(out, age); break;
    case SpellElement::Ice: frost(out, age); break;
    case SpellElement::Lightning: thunder(out, age); break;
    }
}

// 伤害区已经消失，仍受影响的敌人带着自己的余焰、冰棱和电弧移动。
// 沿用怪物呼吸相位，停表、减速与复用均跟随该个体。
void SpellMotion::status(Pose& out, const ResearchEnemyStatus& state, Vec2 center, float radius, float phase)
{
    const float s = radius / 25;
    if (state.frozen())
        out.add("spell-flake", center, .48f*s, .48f*s, 0, .82f, 0xffffff, Plane::Ground);
    if (state.shocked())
    {
        const float glow = .83f + .17f*std::sin(phase*5);
        out.add("spell-arc", center, .51f*s, .48f*s, phase, glow, 0xffffff, Plane::Ground);
        out.add("spell-surge", center + Vec2(0,1.25f*radius), .31f*s, .26f*s, .25f, glow);
    }
    for (float side : {-1.f, 1.f})
    {
        const float flicker = std::sin(phase*3 + side);
        const auto root = center + Vec2(side*.94f*radius, -.84f*radius);
        if (state.burning())
            out.add("spell-flame", root, .47f*s, (.61f+.12f*flicker)*s, .21f*side+.12f*flicker,
                    .92f, 0xffffff, Plane::Ground);
        if (state.frozen())
            out.add("spell-ice", root, .38f*s, .38f*s, side*.45f, .9f+.1f*flicker,
                    0xffffff, Plane::Ground);
    }
}

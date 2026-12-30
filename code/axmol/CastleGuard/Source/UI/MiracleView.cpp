#include "UI/MiracleView.h"
#include "Scene/CastleWorldLayout.h"
#include "UI/BowMotion.h"

#include <cmath>

using namespace ax;
using namespace bow_motion;
using Effect = oath::Miracles::Effect;

namespace
{
Vec2 radial(float angle, float r) { return {r * std::cos(angle), r * std::sin(angle)}; }

float gleam(float phase) { return .5f - .5f * std::cos(tau * phase); }
}

void MiracleView::init(Node* battleRoot)
{
    _floor.init(battleRoot, 1);
    _front.init(battleRoot, 4);
}

void MiracleView::layout(const Rect& screen, Vec2 mount)
{
    _screen = screen;
    _gate = {screen.getMidX(), screen.getMinY() + castle_world_layout::obliqueWallTop(screen.size)};
    _motion.relayout(mount);
    render();
}

void MiracleView::clear()
{
    _motion = {};
    _floor.clear();
    _front.clear();
}

void MiracleView::play(Effect event, Vec2 bow, Vec2 focus, float direction,
                       const oath::OathTuning& tuning, const oath::Miracles& powers)
{
    if (event == Effect::None) return;
    _motion.play(event, bow, focus, direction, tuning, powers);
    render();
}

void MiracleView::advance(float seconds, const oath::Miracles& powers, Vec2 focus, float radius)
{
    if (_motion.effect == Effect::None) return;
    _motion.advance(seconds, powers, focus, radius);
    render();
}

void MiracleView::render()
{
    switch (_motion.effect)
    {
    case Effect::Slow:   clockFace(); break;
    case Effect::Pierce: pierce(); impacts(); break;
    case Effect::Shield: barrier(); break;
    case Effect::Mark:   mark(); break;
    case Effect::Volley: volley(); impacts(); break;
    case Effect::None:   break;
    }
    _floor.finish();
    _front.finish();
}

// 从弓心升起，外圈锁止后指针按真实剩余时间扫过一周。旋转齿轮压在怪物身后。
void MiracleView::clockFace()
{
    const auto& m = _motion;
    const float open = ease(0, .36f, m.age);
    const float settle = ease(.34f, .84f, m.age);
    const float close = ease(0, .23f, m.slowLeft);
    const float power = (.94f - .35f * settle) * close;
    const float turn = 1 - m.slowLeft / std::max(.001f, m.slowDuration);
    const Vec2 center = m.origin + Vec2(0, (.32f + .68f * open) * _screen.size.height * .29f);
    const float scale = (.62f + .83f * open - .22f * settle) * _screen.size.width / 720;
    _floor.draw("oath-glow-ice", center, scale * 8, scale * 8, 0, power * .61f);
    _floor.draw("miracle-clock", center, scale, scale, .87f * (open - 1), power);
    _floor.draw("miracle-gear", center, scale, scale, -turn * pi - open * 1.3f, power);
    _floor.draw("miracle-hand", center, scale, scale, turn * tau, power);
    for (int i = 0; i < 12; ++i)
    {
        const Vec2 p = center + radial(pi * .5f - tau * i / 12, scale * 119);
        const float twinkle = gleam(i / 12.f - 2 * turn);
        _floor.draw("shot-star", p, scale * .66f, scale * (.65f + twinkle), .23f,
                    power * (.21f + twinkle * .79f));
    }
}

void MiracleView::pierce()
{
    const auto& m = _motion;
    const float t = m.age / MiracleMotion::strikeLife;
    const float angle = pi * .5f - m.heading;
    const Vec2 forward = radial(m.heading, 1);
    const Vec2 across(-forward.y, forward.x);
    // 贯穿在施展时已结算。整条射路先亮，随后金羽沿原方向掠出，弓转向不改变余迹。
    const float reach = std::hypot(_screen.size.width, _screen.size.height);
    const float light = 1 - ease(.12f, .76f, t);
    if (m.width > 0)
        _floor.draw("miracle-dawn", m.origin, m.width / 24, reach / 400, angle, light);
    const float distance = reach * (.12f + .88f * ease(0, .58f, t));
    _front.draw("miracle-spear", m.origin + forward * distance, .86f, 1.25f, angle, light);
    for (int i = 0; i < 18; ++i)
    {
        const float u = saturate(t * 1.3f - (i % 6) * .06f);
        const Vec2 p = m.origin + forward * (reach * (.038f * i + .22f * u)) +
                       across * ((i % 2 ? 1 : -1) * (m.width + 45 * u));
        _floor.draw("shot-feather", p, .49f, .74f, angle + std::sin(i + 5 * u), gleam(u));
    }
}

void MiracleView::barrier()
{
    const auto& m = _motion;
    const float t = m.blockAge / MiracleMotion::blockLife;
    const float flash = (1 - t) * (1 - t);
    const float x = m.blockX.value_or(_gate.x);
    const float scale = _screen.size.width / 720;
    if (m.shield > 0)
    {
        // 金线从中央往两侧依次接合。受击造成的局部凹陷沿护板传递。
        for (int i = -3; i <= 3; ++i)
        {
            const float slot = _screen.size.width / 7;
            const Vec2 base = _gate + Vec2(slot * i, -2);
            const float u = m.age - .045f * std::abs(i);
            const float lift = ease(-.12f, .18f, u);
            const float delay = std::abs(x - base.x) / _screen.size.width;
            const float hit = (1 - ease(0, .5f, delay)) * impulse(t - .65f * delay, -.08f, .14f, .58f);
            const float crest = .13f * impulse(u, .02f, .2f, .38f);
            const float height = .75f * lift + crest - .18f * hit;
            _floor.draw("miracle-panel", base, slot / 100, scale * std::max(.01f, height), 0,
                        lift * (.65f + .11f * gleam(u * .55f) + .24f * hit));
            _floor.draw("shot-star", base + Vec2(0, scale * 39 * height), .61f, .67f, .1f,
                        lift * (.19f + .62f * gleam(.8f * u + .13f * i) + flash));
        }
    }
    // 普通屏障耗尽时整排撤下。保留能再挡一次重击的盾徽和危城救赎的金星。
    const Vec2 emblem = _gate + Vec2(0, 23 * scale);
    if (m.shield > 0 || m.heavy)
    {
        const float spread = ease(0, .29f, m.age);
        const float size = scale * (.51f + .25f * impulse(m.age, .04f, .28f, .85f) + .11f * flash);
        for (float side : {-1.f, 1.f})
            _floor.draw("miracle-wing", emblem + Vec2(side * 25 * size, 0), side * size, size,
                        side * (.84f * (1 - spread) + .09f * flash), spread);
        _floor.draw("miracle-ward", emblem, size, size, 0, .98f);
    }
    if (m.lastStand)
        _floor.draw("shot-star", emblem, .87f, 1 + .52f * gleam(m.age), 0, .92f);
    if (t < 1)
    {
        const Vec2 impact(x, _gate.y + 11 * scale);
        _front.draw("oath-glow-ice", impact, 4 + 2 * t, 2, 0, flash);
        _front.draw("shot-impact", impact, 1 + t, 1 + t, 0, 1 - t);
        if (m.rescued)
        {
            for (float side : {-1.f, 1.f})
                _front.draw("miracle-wing", impact, side * (1 + .46f * t), 1, -.45f * side * t, 1 - t);
            _front.draw("shot-star", impact, 2, 3 + t, 0, 1 - t);
        }
        for (int i = 0; i < 8; ++i)
        {
            const Vec2 drift = radial((i + .5f) * pi / 8, (54 + 16 * (i % 3)) * t) - Vec2(0, 36 * t * t);
            _front.draw("oath-shard", impact + drift, .32f, .44f, i + 4 * t, 1 - t);
        }
    }
}

void MiracleView::mark()
{
    const auto& m = _motion;
    const float lock = ease(0, .26f, std::min(m.age, m.transferAge));
    const float radius = std::max(32.f, m.targetRadius * 1.4f);
    const float size = radius / 55 * (1.48f - .48f * lock);
    const float pulse = gleam(.92f * m.age);
    _floor.draw("miracle-brand", m.center, size, size, .75f * (1 - lock) + .18f * pulse, .98f);
    // 目标转移时只有碎光牵向新主，旧印立即消失。靠近战场上沿时印记改落在身下。
    const float side = m.center.y + radius + 104 > _screen.getMaxY() ? -1.f : 1.f;
    const Vec2 tip = m.center + Vec2(0, side * (radius + 25 + (1 - lock) * 24 + 4 * pulse));
    _front.draw("miracle-writ", tip, .63f, .63f, side > 0 ? 0 : pi, 1);
    _front.draw("shot-star", tip, .46f, .69f, 0, .88f * pulse);
    if (m.transferAge < MiracleMotion::transferLife)
        for (int i = 0; i < 6; ++i)
        {
            const float u = saturate(m.transferAge / MiracleMotion::transferLife * 1.5f - .09f * i);
            const Vec2 p = m.previous + (m.center - m.previous) * u + Vec2(0, 164 * u * (1 - u));
            _front.draw("shot-star", p, .72f, .72f, 0, gleam(u));
        }
}

void MiracleView::volley()
{
    const auto& m = _motion;
    const float t = m.age / MiracleMotion::strikeLife;
    const float r = m.width / 160;
    _floor.draw("miracle-verdict", m.center, r, r, -.22f * t, 1 - ease(.33f, 1, t));
    _floor.draw("oath-glow-gold", m.center, m.width / 20, m.width / 20, 0, .76f * (1 - t));
    for (int i = 0; i < 8; ++i)
    {
        const float a = pi * .5f + i * tau / 8 + .22f * t;
        const Vec2 p = m.center + radial(a, m.width * .91f);
        _floor.draw("shot-star", p, .8f, 1.9f * (1 - t), pi * .5f - a, 1 - t);
    }
}

void MiracleView::impacts()
{
    const auto& m = _motion;
    const float t = m.age / MiracleMotion::strikeLife;
    const bool rain = m.effect == Effect::Volley;
    for (size_t i = 0; i < m.hitCount; ++i)
    {
        const Vec2 p = m.impacts[i];
        if (rain)
        {
            const float tilt = .35f * std::clamp((m.center.x - p.x) / std::max(1.f, m.width), -1.f, 1.f);
            _front.draw("miracle-judgment", p, .75f, .98f - .69f * ease(0, .8f, t), -tilt, 1 - ease(.16f, .81f, t));
        }
        const float scale = .81f + .72f * ease(0, .39f, t);
        _front.draw("shot-impact", p, scale, scale, rain ? 0 : pi * .5f - m.heading, 1 - t);
    }
}

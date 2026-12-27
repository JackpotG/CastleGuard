#include "UI/BowRelease.h"
#include "audio/AudioEngine.h"

using namespace ax;
using namespace bow_motion;

namespace
{
constexpr const char* DIVINE_SHOT = "audio/divine-shot.wav";
constexpr const char* DIVINE_SALVO = "audio/divine-salvo.wav";
}

void BowRelease::init(Node* pivot, Node* front)
{
    _wings = Node::create();
    pivot->addChild(_wings, 2);
    for (auto& wing : _feathers)
        for (int rank = 0; rank < 3; ++rank)
            wing[rank].init(_wings, "pinion-" + std::to_string(rank), 2 - rank);
    _burst = Node::create();
    pivot->addChild(_burst, 5);
    _foreground = Node::create();
    front->addChild(_foreground);
    _seal.init(_burst, "oath-seal-0");
    _edge.init(_foreground, "oath-edge-2");
    _shock.init(_burst, "oath-shock", 1);
    _wave.init(_burst, "oath-wave", 2);
    _light.init(_burst, "oath-glow-gold", 3);
    _flash.init(_burst, "oath-flash", 4);
    for (auto& spark : _sparks) spark.init(_burst, "oath-flicker-0", 2);
    clear();
    AudioEngine::preload(DIVINE_SHOT);
    AudioEngine::preload(DIVINE_SALVO);
}

void BowRelease::clear()
{
    _seconds = 1;
    _burst->setVisible(false);
    _foreground->setVisible(false);
}

void BowRelease::launch(float heading, float interval, float time, bool divine)
{
    _seconds = 0;
    _divine = divine;
    _burst->setRotation(90.f - degrees * heading);
    _foreground->setRotation(_burst->getRotation());
    _strength = .36f + .64f * ease(.06f, .65f, interval);
    if (time >= _nextSound)
    {
        AudioEngine::play2d(interval < .48f ? DIVINE_SALVO : DIVINE_SHOT, false, .25f + .53f * _strength);
        _nextSound = time + .105f;
    }
}

void BowRelease::imprint()
{
    const int frame = _divine ? sealFrame(_seconds) : -1;
    // 近侧的金线短暂掠过箭杆。前后两层严格共用帧号与同一个发射方向。
    const bool edge = frame >= 2 && frame <= 6;
    _foreground->setVisible(edge);
    if (frame < 0) { _seal.hide(); return; }
    constexpr float y = -(Bolt::reach + 925.f * sealAt);
    _seal.frame("oath-seal-", frame);
    _seal.show(0, y, 1, 1, 0, _strength);
    if (edge)
    {
        _edge.frame("oath-edge-", frame);
        _edge.show(0, y, 1, 1, 0, _strength);
    }
}

void BowRelease::update(const Pose& v, float dt, float beat, float turn)
{
    wings(v, beat, turn);
    if (_seconds >= 1) return;
    _seconds += dt;
    if (_seconds > .40f) { clear(); return; }
    _burst->setVisible(true);
    imprint();
    const float power = _strength * (_divine ? 1.f : .4f);
    const float strike = power * impulse(_seconds, 0, .038f, .148f);
    _flash.show(0, -v.height, 3.3f, .82f, 0, strike);
    _light.show(0, -v.height, 2.4f, .9f, 0, .88f * strike);
    const float u = saturate(_seconds / .28f);
    const float spread = u * (2 - u);
    const float x = (11 + 100 * spread) / 56;
    const float y = (5 + 20 * spread) / 14;
    _shock.show(0, -5 - 14 * spread + 11.3f * y, x, y, 0,
                power * v.open * impulse(_seconds, .01f, .071f, .28f));
    _wave.show(0, 0, .6f + .9f * spread, 1, 0, power * impulse(_seconds, 0, .033f, .19f));
    const float spark = impulse(_seconds, .068f, .12f, .37f);
    for (int i = 0; i < 2; ++i)
    {
        if (spark <= 0) { _sparks[i].hide(); continue; }
        _sparks[i].frame("oath-flicker-", std::clamp(int((_seconds - .068f) / .042f), 0, 6));
        _sparks[i].show(0, 0, i ? 1 : -1, 1, 0, power * v.open * spark);
    }
}

void BowRelease::wings(const Pose& v, float beat, float turn)
{
    _wings->setRotation(turn * degrees);
    // 从 pinion-0..2 的铰点量至羽尖，剔除外围的透明光晕。
    constexpr float width[] = {116.f, 99.f, 96.5f};
    constexpr float height[] = {81.f, 57.f, 33.f};
    for (int rank = 0; rank < 3; ++rank)
    {
        const float spread = ease(.01f + rank * .08f, .78f + rank * .11f, v.lift);
        const float age = v.age - (2 - rank) * .017f;
        const float wave = impulse(age, 0, .084f, .265f) - .23f * impulse(age, .18f, .293f, .448f);
        const float fan = wave * (.2f + .8f * v.open);
        const float sx = .85f + .11f * spread + .028f * fan;
        const float sy = .74f + .21f * spread + .019f * std::sin(v.time * tau / 3) - .078f * fan + .08f * beat;
        const float y = -11 * v.lift - 8 * v.open - v.wings + 1.9f * fan;
        for (int side = 0; side < 2; ++side)
        {
            const float s = side ? 1.f : -1.f;
            const float angle = s * (.008f * spread - .014f * v.open * v.follow + (.162f + .048f * rank) * fan);
            const float x = s * ((16 + 2 * v.open) * sx + 2 * fan);
            const float fold = featherFit(turn, x, y, angle, s * sx * width[rank], sy * height[rank]);
            _feathers[side][rank].show(x, y, s * sx * fold, sy * fold, angle);
        }
    }
}

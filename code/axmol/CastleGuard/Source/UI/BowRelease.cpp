#include "UI/BowRelease.h"
#include "audio/AudioEngine.h"
#include "Scene/KingdomLayout.h"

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
    for (int side = 0; side < 2; ++side)
    {
        auto* mirror = Node::create();
        mirror->setScaleX(side ? 1.f : -1.f);
        _wings->addChild(mirror);
        for (int rank = 0; rank < 3; ++rank)
            _feathers[side][rank].init(mirror, "pinion-" + std::to_string(rank), 2 - rank);
    }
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
    // 金印留在城垛外侧，位置不随搭弦时的拉距改变。
    constexpr float y = -(kingdom_layout::pivotDepth + 8.5f);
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
    // 瞄准只转动整对飞羽。文字由上层独立绘制，不参与弓的几何计算。
    _wings->setRotation(turn * degrees);
    for (int rank = 0; rank < 3; ++rank)
    {
        const auto feather = v.pinion(rank, beat);
        for (auto& wing : _feathers)
            wing[rank].show(feather.x, feather.y, feather.sx, feather.sy, feather.angle);
    }
}

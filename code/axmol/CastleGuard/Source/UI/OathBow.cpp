#include "UI/OathBow.h"

#include "Battle/BowPose.h"
#include "UI/KingdomArt.h"
#include "audio/AudioEngine.h"

#include <algorithm>
#include <cmath>

using namespace ax;
namespace
{
constexpr float PI = 3.14159265f;
constexpr int FULL_DRAW_FRAME = 8;
float smooth(float x)
{
    x = std::clamp(x, 0.f, 1.f);
    return x * x * (3 - 2 * x);
}

void opacity(Node* node, float value)
{
    node->setOpacity(static_cast<uint8_t>(255 * std::clamp(value, 0.f, 1.f)));
}
}

void OathBow::init(Node* world)
{
    _root = Node::create();
    world->addChild(_root, 4);
    _aura = KingdomArt::place(_root, "aura", 0, 0, -3);
    _blaze = KingdomArt::place(_root, "rescue", 0, 0, -2);
    _wave = KingdomArt::place(_root, "ripple", 0, 0, -1);
    _mount.init(_root);
    _seal = KingdomArt::place(_root, "seal", 0, 0, 1);
    _rotor = Node::create();
    _root->addChild(_rotor, 2);
    _release.init(_root, _rotor);
    _drawFrame = FULL_DRAW_FRAME;
    _bow = KingdomArt::place(_rotor, "bow-" + std::to_string(_drawFrame), 0, 0, 1);
    _star = KingdomArt::place(_rotor, "lights", -2, 4, 2);
    _sweep = DrawNode::create();
    _root->addChild(_sweep, 3);
    for (auto& mote : _motes) mote = KingdomArt::place(_root, "lights", 0, 0, 3);
    _root->setVisible(false);
}

void OathBow::layout(Vec2 pivot, float scale)
{
    _root->setPosition(pivot);
    _root->setScale(scale);
}

void OathBow::silence()
{
    if (_music >= 0) AudioEngine::stop(_music);
    _music = -1;
}

void OathBow::switchMode(bool automatic, bool crisis)
{
    _from = _deployment;
    _automatic = automatic;
    _crisis = crisis;
    _duration = automatic ? 1.35f : crisis ? 1.53f : 1.18f;
    _elapsed = 0;
    AXLOGI("[OathTower] mount={} crisis={}", automatic ? "rise" : "descend", crisis);
}

void OathBow::descend(bool crisis)
{
    switchMode(false, crisis);
    if (crisis)
    {
        if (_music >= 0) AudioEngine::setVolume(_music, .035f);
        AudioEngine::play2d("audio/oath-bell.wav", false, .8f);
    }
}

void OathBow::bless()
{
    _blessing = 1.3f;
}

void OathBow::playMusic(bool playing)
{
    if (!playing) { silence(); return; }
    if (_crisis && _elapsed < 1.f) return;
    if (_music >= 0 && _watchMusic == _automatic)
    {
        if (_crisis) AudioEngine::setVolume(_music, .28f);
        return;
    }
    silence();
    _watchMusic = _automatic;
    _music = AudioEngine::play2d(_automatic ? "audio/oath-watch.wav" : "audio/oath-divine.wav", true, .28f);
}

const char* OathBow::transitionText() const
{
    if (_duration <= 0 || _elapsed >= 2.25f) return "";
    if (_crisis) return "三声急钟，神明降临。";
    return _automatic ? "钟声传至城头，机架托起圣弓。" : "机架沉入城墙，圣弓重展光翼。";
}

void OathBow::update(float dt, bool visible, bool playing, int tier, bool automatic, float heading,
                     float remaining, float duration)
{
    _root->setVisible(visible);
    if (!visible) { silence(); return; }
    if (automatic != _automatic) switchMode(automatic, false);
    _time += dt;
    _elapsed += dt;
    _blessing = std::max(0.f, _blessing - dt);
    const float phase = _duration > 0 ? std::min(1.f, _elapsed / _duration) : 1;
    _deployment = _from + ((automatic ? 1.f : 0.f) - _from) * (.55f * phase + .45f * smooth(phase));
    playMusic(playing && tier > 0);
    const auto pose = BowPose::sample(remaining, duration);
    const float turn = PI * .5f - heading;
    _rotor->setRotation(AX_RADIANS_TO_DEGREES(turn));
    const int drawFrame = static_cast<int>(std::round(pose.draw * FULL_DRAW_FRAME - 3 * pose.rebound));
    if (drawFrame != _drawFrame)
    {
        _drawFrame = drawFrame;
        KingdomArt::frame(_bow, (drawFrame < 0 ? "spring-" : "bow-") + std::to_string(std::abs(drawFrame)));
    }
    _mount.pose(_deployment, tier, turn, _time * 36 - turn * 97 + pose.draw * 65);
    animateLight(phase, 1 - smooth(_deployment), pose);
    _sweep->clear();
    if (playing && duration >= .32f && pose.progress < 1)
    {
        const auto point = [](float f) { return Vec2(std::sin(f * 2 * PI), std::cos(f * 2 * PI)) * 42; };
        for (float t = 0; t < pose.progress; t += 1.f / 80)
            _sweep->drawSegment(point(t), point(std::min(t + 1.f / 80, pose.progress)), 1.35f, {1, .9f, .45f, .93f});
        _sweep->drawSolidCircle(point(pose.progress), 2.15f, 0, 12, {1, 1, .96f, 1});
    }
    if (phase == 1) _crisis = false;
}

void OathBow::animateLight(float phase, float lift, const BowPose& pose)
{
    const float pulse = std::sin(_time * 2.2f);
    const float flash = phase < 1 ? std::sin(phase * PI) : 0.f;
    const float blessing = std::sin(PI * _blessing / 1.3f);
    float beat = 0;
    if (_crisis)
        for (float at : {.07f, .38f, .79f}) beat += smooth(1 - std::abs(phase - at) / .10f);
    // 机架托住弓身时，保留羽毛的白金高光和弓心晶光，神明接手才完全舒展双翼。
    _release.update(pose, pulse, lift, beat);
    _aura->setScale((.86f + .14f * lift + .024f * pulse) / 1.5f);
    opacity(_aura, .76f + .19f * lift + .05f * pulse);
    opacity(_seal, smooth((lift - .54f) / .46f) * (.91f + .08f * pulse));
    _seal->setVisible(lift > .54f);
    const float power = flash * (_crisis ? .92f : _automatic ? .23f : .54f) + .55f * blessing;
    _blaze->setVisible(power > .001f);
    _blaze->setScale(.68f + .19f * power + .2f * beat);
    opacity(_blaze, power + beat * .2f);
    _wave->setVisible(!_automatic && phase < 1);
    _wave->setScale(.4f + phase * (_crisis ? 1.65f : .98f));
    opacity(_wave, flash * (1 - phase) * 1.4f);
    _star->setScale(.22f + .06f * pulse + .55f * power + .29f * beat);
    opacity(_star, .74f + .16f * pulse + power);
    for (size_t i = 0; i < _motes.size(); ++i)
    {
        const float u = std::fmod(_time * (.47f + (i % 3) * .08f) + i * .633f, 1.f);
        auto* mote = _motes[i];
        const float x = std::sin(i * 8.31f) * 98;
        mote->setPosition(x + 3 * std::sin(i + _time), std::abs(x) * .23f - 18 + u * (73 + 100 * power));
        mote->setScale((i % 3 ? .065f : .13f) + power * .11f);
        opacity(mote, std::sin(PI * u) * (.55f + .23f * lift + .35f * flash));
    }
}

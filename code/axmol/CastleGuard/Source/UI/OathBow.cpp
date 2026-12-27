#include "UI/OathBow.h"
#include "audio/AudioEngine.h"

using namespace ax;
using namespace bow_motion;

void OathBow::init(Node* world, Node* battle)
{
    _root = Node::create();
    world->addChild(_root, 4);
    _front = Node::create();
    world->addChild(_front, 7);
    _rotor = Node::create();
    _root->addChild(_rotor, 4);
    _mount.init(_root);
    _orbit.init(_root);
    _limbs.init(_rotor);
    _release.init(_root, _front);
    _blaze.init(_root, "rescue", -2);
    _wave.init(_root, "ripple", -1);
    _caption.init(battle);
}

void OathBow::layout(Vec2 pivot, float scale)
{
    for (auto* layer : {_root, _front})
    {
        layer->setPosition(pivot);
        layer->setScale(scale);
    }
    _release.clear();
    _caption.layout(pivot, scale);
}

void OathBow::silence()
{
    if (_music >= 0) AudioEngine::stop(_music);
    _music = -1;
}

void OathBow::switchMode(bool automatic, bool crisis)
{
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

const Pose& OathBow::update(float dt, bool playing, int tier, bool automatic, float heading,
                            const BowPose& reload, std::optional<float> departingNock)
{
    if (automatic != _automatic) switchMode(automatic, false);
    _time += dt;
    _elapsed += dt;
    _blessing = std::max(0.f, _blessing - dt);
    // 反向接管只换方向，不能把半开的弓臂或正在回弹的弦重置为端点。
    if (_duration > 0) _handoff = saturate(_handoff + (automatic ? -dt : dt) / _duration);
    _pose = Pose::sample(std::fmod(_time, 24.f), _handoff, reload, departingNock);
    playMusic(playing && tier > 0);
    const float turn = pi * .5f - heading;
    _rotor->setRotation(turn * degrees);
    const float deployment = 1 - ease(.01f, .61f, _handoff);
    _mount.pose(deployment, tier, turn, (_pose.time * tau / 6 + deployment * 1.4f) * degrees);
    _orbit.update(_pose);
    _limbs.update(_pose);

    const float phase = _duration > 0 ? saturate(_elapsed / _duration) : 1;
    float beat = 0;
    if (_crisis)
        for (float at : {.07f, .38f, .79f}) beat += ease(0, 1, 1 - std::abs(phase - at) / .10f);
    const float power = (_crisis ? .92f * std::sin(pi * phase) : 0.f)
                        + .55f * std::sin(pi * _blessing / 1.3f);
    const float size = .68f + .19f * power + .2f * beat;
    _blaze.show(0, 0, size * .5f, size * .5f, 0, power + beat * .2f);
    const float ripple = .4f + phase * 1.65f;
    _wave.show(0, 0, ripple, ripple, 0, (_crisis ? 1.4f : 0.f) * (1 - phase) * std::sin(pi * phase));
    _release.update(_pose, dt, beat, turn);
    if (phase >= 1) _crisis = false;
    return _pose;
}

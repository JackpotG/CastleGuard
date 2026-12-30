#include "UI/OathBow.h"
#include "audio/AudioEngine.h"

using namespace ax;
using namespace bow_motion;

void OathBow::init(Node* world)
{
    _root = Node::create();
    world->addChild(_root, 4);
    // 提示与弓身共用世界坐标，绘制在飞羽上方，保持独立的朝向和尺寸。
    _caption.init(world, 5);
    _front = Node::create();
    world->addChild(_front, 7);
    _rotor = Node::create();
    _root->addChild(_rotor, 4);
    _mount.init(_root);
    _orbit.init(_root);
    _limbs.init(_rotor);
    _awakening.init(_rotor);
    _release.init(_root, _front);
    _blaze.init(_root, "rescue", -2);
    _wave.init(_root, "ripple", -1);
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

void OathBow::prepareReturn(bool mounted)
{
    _awakening.clear();
    _handoff.prepare(mounted);
    _caption.announce();
}

void OathBow::welcome()
{
    AXLOGI("[OathTower][City] bow welcome from={}", automatic() ? "machine" : "divine");
    setControl(false);
    _awakening.begin();
}

void OathBow::setControl(bool automatic, bool crisis)
{
    if (!_handoff.request(automatic, crisis)) return;
    _awakening.clear();
    _caption.announce();
    AXLOGI("[OathTower] mount={} crisis={}", automatic ? "rise" : "descend", crisis);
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
    if (crisis() && _handoff.elapsed() < 1.f) return;
    if (_music >= 0 && _watchMusic == automatic())
    {
        if (crisis()) AudioEngine::setVolume(_music, .28f);
        return;
    }
    silence();
    _watchMusic = automatic();
    _music = AudioEngine::play2d(automatic() ? "audio/oath-watch.wav" : "audio/oath-divine.wav", true, .28f);
}

const Pose& OathBow::update(float dt, bool audible, int tier, float heading,
                            const BowPose& reload, std::optional<float> departingNock)
{
    _time += dt;
    _handoff.advance(dt);
    _blessing = std::max(0.f, _blessing - dt);
    _pose = Pose::sample(std::fmod(_time, 24.f), _handoff.position(), reload, departingNock);
    playMusic(audible && tier > 0);
    const float turn = pi * .5f - heading;
    _rotor->setRotation(turn * degrees);
    const float deployment = 1 - ease(.01f, .61f, _handoff.position());
    _mount.pose(deployment, tier, turn, (_pose.time * tau / 6 + deployment * 1.4f) * degrees, _pose);
    _orbit.update(_pose);
    _limbs.update(_pose);
    _awakening.update(dt, _pose);

    const float phase = _handoff.phase();
    float beat = 0;
    if (crisis())
        for (float at : {.07f, .38f, .79f}) beat += ease(0, 1, 1 - std::abs(phase - at) / .10f);
    const float power = (crisis() ? .92f * std::sin(pi * phase) : 0.f)
                        + .55f * std::sin(pi * _blessing / 1.3f);
    const float size = .68f + .19f * power + .2f * beat;
    _blaze.show(0, 0, size * .5f, size * .5f, 0, power + beat * .2f);
    const float ripple = .4f + phase * 1.65f;
    _wave.show(0, 0, ripple, ripple, 0, (crisis() ? 1.4f : 0.f) * (1 - phase) * std::sin(pi * phase));
    _release.update(_pose, dt, beat, turn);
    return _pose;
}

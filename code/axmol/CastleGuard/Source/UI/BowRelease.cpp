#include "UI/BowRelease.h"

#include "Battle/BowPose.h"
#include "UI/KingdomArt.h"
#include "audio/AudioEngine.h"

#include <algorithm>
#include <cmath>

using namespace ax;

namespace
{
constexpr float PI = 3.14159265f;
constexpr const char* DIVINE_SHOT = "audio/divine-shot.wav";
constexpr const char* DIVINE_SALVO = "audio/divine-salvo.wav";

float ramp(float t)
{
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3 - 2 * t);
}

void intensity(Sprite* sprite, float amount)
{
    sprite->setVisible(amount > .005f);
    if (sprite->isVisible()) sprite->setOpacity(static_cast<uint8_t>(std::min(1.f, amount) * 255));
}
}  // namespace

void BowRelease::init(Node* pivot, Node* rotor)
{
    _wings = Node::create();
    _wings->setCascadeOpacityEnabled(true);
    rotor->addChild(_wings);
    for (int side = 0; side < 2; ++side)
    {
        const float sign = side ? 1.f : -1.f;
        for (int rank = 0; rank < 3; ++rank)
        {
            auto* plume = KingdomArt::place(_wings, "pinion-" + std::to_string(rank), sign * 16, 0, 2 - rank);
            plume->setScaleX(sign * plume->getScaleX());
            _feathers[side][rank] = plume;
        }
        _charge[side] = KingdomArt::place(rotor, "shot-star", 0, 0, 3);
        _charge[side]->setVisible(false);
    }
    _burst = Node::create();
    pivot->addChild(_burst, 4);
    _wave = KingdomArt::place(_burst, "shot-arc");
    _core = KingdomArt::place(_burst, "shot-core", 0, 0, 1);
    for (int i = 0; i < static_cast<int>(_sparks.size()); ++i)
        _sparks[i] = KingdomArt::place(_burst, i % 4 < 2 ? "shot-feather" : "shot-star", 0, 0, 2);
    _burst->setVisible(false);
    AudioEngine::preload(DIVINE_SHOT);
    AudioEngine::preload(DIVINE_SALVO);
}

void BowRelease::launch(float heading, float interval, float time)
{
    _burst->setRotation(90.f - AX_RADIANS_TO_DEGREES(heading));
    _burst->setVisible(true);
    // 连射收敛亮度和声压。极端攻速下只限制叠音，不限制箭数。
    _strength = .36f + .64f * ramp((interval - .06f) / .59f);
    if (time >= _nextSound)
    {
        // 快速连射只留下气浪的前半拍，避免长尾在多次齐射之间积累。
        AudioEngine::play2d(interval < .48f ? DIVINE_SALVO : DIVINE_SHOT, false, .25f + .53f * _strength);
        _nextSound = time + .105f;
    }
}

void BowRelease::update(const BowPose& pose, float pulse, float lift, float beat)
{
    const float age = _burst->isVisible() ? std::min(1.f, pose.progress / .48f) : 1.f;
    spread(age, pulse, lift, beat);
    gather(pose, pulse);
    if (age < 1.f) radiate(age);
    else _burst->setVisible(false);
}

void BowRelease::spread(float age, float pulse, float lift, float beat)
{
    _wings->setScale(.85f + .15f * lift, .74f + .26f * lift + .022f * pulse + .08f * beat);
    _wings->setOpacity(static_cast<uint8_t>(255 * (.95f + .05f * lift)));
    // 羽根先随弓臂向下吃力，羽尖错开时间向上掀开，最后回到各自的静止角度。
    for (int rank = 0; rank < 3; ++rank)
    {
        const float t = std::clamp((age - .045f * rank) / .88f, 0.f, 1.f);
        const float impulse = -8.f * ramp(t / .11f) + (21.f - rank * 3.f) * ramp((t - .11f) / .25f)
                              - (13.f - rank * 3.f) * ramp((t - .36f) / .64f);
        const float angle = impulse * (.58f + .42f * _strength);
        _feathers[0][rank]->setRotation(angle);
        _feathers[1][rank]->setRotation(-angle);
    }
}

void BowRelease::radiate(float age)
{
    const float open = 1 - (1 - age) * (1 - age);
    const float fade = 1 - ramp((age - .17f) / .83f);
    _core->setScale(.47f + .18f * age);
    // 连射首帧可能已经过了十几毫秒。低亮度的亮峰稍作停留，仍在搭箭前熄灭。
    const float peak = .53f * (1.f - _strength);
    intensity(_core, _strength * (1 - ramp((age - peak) / .46f)));
    _wave->setScale(.16f + .42f * open, .18f + .36f * open);
    _wave->setPositionY(9 + 47 * open);
    intensity(_wave, _strength * fade);
    for (size_t i = 0; i < _sparks.size(); ++i)
    {
        const float side = i % 2 ? 1.f : -1.f;
        const int band = static_cast<int>(i / 2);
        auto* spark = _sparks[i];
        const float t = std::max(0.f, open - band * .04f);
        const float x = 20 + (42 + band * 23) * t;
        const float y = 3 + (165 - band * 26) * t - 49 * age * age;
        spark->setPosition(side * x, y);
        spark->setRotation(side * (15 + 13 * band + 98 * age));
        spark->setScale((band % 2 ? .25f : .19f) * (1.f - .42f * age));
        intensity(spark, _strength * fade * ramp(t / .14f));
    }
}

void BowRelease::gather(const BowPose& pose, float pulse)
{
    // 两端的弦光随新箭向箭尾会合。满弦后只留一点呼吸光，不重复播放放箭。
    const float glow = std::sin(PI * pose.draw);
    const float t = 1 - pose.draw;
    for (int side = 0; side < 2; ++side)
    {
        auto* light = _charge[side];
        const float hold = side ? 0.f : (.32f + pulse * .10f) * pose.draw;
        intensity(light, pose.arrow * (.96f * glow + hold));
        if (!light->isVisible()) continue;
        light->setPosition((side ? 1.f : -1.f) * BowPose::halfSpan * t,
                           -(pose.nockDepth() * pose.draw + pose.tipDepth() * t));
        light->setScale(.23f + .15f * glow);
    }
}

#include "UI/OathArrow.h"

using namespace bow_motion;

void OathArrow::attach(ax::Node* parent)
{
    if (!_art)
    {
        _art = ax::Node::create();
        _art->setCascadeOpacityEnabled(true);
        _art->setRotation(90); // 图稿朝上，弹道局部 +X 向前
        parent->addChild(_art);
        _lamp.init(_art, "oath-point-light", -1);
        _head.init(_art, "oath-head-0", 1);
        _shaft.init(_art, "oath-shaft");
        _tail.init(_art, "oath-tail", 1);
        _point.init(_art, "oath-point-magic", 2);
        _spark.init(_art, "oath-flash", 2);
        _lock.init(_art, "oath-star", 2);
        for (auto& stream : _stream) stream.init(_art, "oath-glow-ice", 2);
    }
    _art->setVisible(true);
}

void OathArrow::hide()
{
    _trail.hide();
    if (_art) _art->setVisible(false);
}

void OathArrow::shape(float power)
{
    _head.frame("oath-head-", static_cast<int>(std::round(4 * saturate(power))));
    _head.show();
    const float stretch = std::max(.1f, (_bolt.length() - 64) / 40);
    _shaft.show(0, 32 * (1 - stretch), 1, stretch);
    _tail.show(0, _bolt.length());
}

void OathArrow::place()
{
    const float growth = _critical ? 1 + .22f * ease(.02f, .09f, _age) : 1;
    _art->setPositionX(_bolt.offset(_distance));
    _art->setScale(_bolt.width * growth, growth);
}

void OathArrow::nock(const Pose& pose, int count)
{
    _bolt = pose.bolt;
    _distance = _age = 0;
    _critical = false;
    _point.hide();
    place();
    const float power = pose.lift * ease(.53f, .96f, pose.load);
    shape(power);
    const float alpha = power / std::sqrt(static_cast<float>(count));
    const float pulse = .5f + .5f * std::sin(pose.time * tau);
    const float lock = impulse(pose.age, .56f, .717f, .79f);
    _lamp.show(0, 0, 1, 1, 0, alpha * (.85f + .15f * pulse));
    _spark.show(0, 0, (.52f + .15f * pulse + .41f * lock), (.23f + .05f * pulse + .15f * lock), 0, alpha);
    _lock.star(0, _bolt.length(), 4 + lock * 4, alpha * (.68f + .21f * pulse));
    const float u = cycle(pose.time * 1.5f + .19f);
    const float y = _bolt.length() - 6 - (_bolt.length() - 14) * u;
    for (int i = 0; i < 2; ++i)
        _stream[i].show(i ? 3.25f : -3.25f, y, .3f, .7f, 0, alpha * .87f * std::sin(pi * u));
}

void OathArrow::launch(bool divine, int count, float interval, bool critical)
{
    _distance = _age = 0;
    _critical = critical;
    _divine = divine;
    _power = 1.f / std::sqrt(static_cast<float>(count));
    shape(divine ? 1.f : 0.f);
    _trail.launch(_art, divine, count, interval);
    _lock.hide();
    for (auto& stream : _stream) stream.hide();
    travel(0, 0);
}

void OathArrow::travel(float dt, float distance)
{
    _age += dt;
    _distance += distance;
    place();
    _trail.advance(_age, _bolt.length());
    const float beat = .5f + .5f * std::cos(32 * _age);
    const float power = _divine ? .57f + .43f * _power : 0.f;
    _point.show(0, 0, 1, 1, 0, power);
    // 飞行中只有刃尖的斜向高光轻闪。搭弦时仍保留原来的蓄光。
    _spark.show(0, 1, .33f, .35f, -.28f, power * beat * beat);
    _lamp.show(0, 1, .74f, .93f, 0, power * .68f);
}

float OathArrow::departingNock() const
{
    return _bolt.tailAt(_distance, _art->getScaleY());
}

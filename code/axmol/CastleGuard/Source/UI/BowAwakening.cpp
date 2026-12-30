#include "UI/BowAwakening.h"
#include <cmath>

using namespace bow_motion;

void BowAwakening::init(ax::Node* rotor)
{
    _root = ax::Node::create();
    rotor->addChild(_root, 8);
    _rays.init(_root, "oath-rays");
    _ring.init(_root, "ripple");
    _heart.init(_root, "oath-star", 2);
    for (auto& light : _lights) light.init(_root, "oath-glow-gold", 1);
    for (auto& star : _glints) star.init(_root, "oath-star", 2);
    clear();
}

void BowAwakening::begin()
{
    _elapsed = 0;
    _root->setVisible(true);
}

void BowAwakening::clear()
{
    _root->setVisible(false);
}

void BowAwakening::update(float dt, const Pose& pose)
{
    if (!_root->isVisible()) return;
    _elapsed += dt;
    if (_elapsed >= 2.f) return clear();

    const float power = impulse(_elapsed, .04f, .59f, 1.65f);
    const float radius = .23f + 1.49f * ease(.18f, 1.46f, _elapsed);
    _rays.show(0, -pose.height, .68f + .8f * power, .82f, 0, .67f * power);
    _heart.star(0, -pose.height, 21 * power, power);
    _ring.show(0, -pose.height, radius, radius, 0, .86f * flare(_elapsed, .18f, 1.5f));

    // 三道光从羽根沿金缘向外，跟随当帧机架的展开量，不改变飞羽尺寸。
    for (int i = 0; i < 3; ++i)
    {
        const auto wing = pose.pinion(i, 0);
        const float u = ease(.45f + .13f * i, 1.65f + .13f * i, _elapsed);
        const float pulse = impulse(u, 0, .51f, 1);
        const float x = (95 - i * 8) * u * wing.sx;
        const float y = -(19 + 32 * u - 10 * i) * u * wing.sy;
        const float c = std::cos(wing.angle), s = std::sin(wing.angle);
        for (int side = 0; side < 2; ++side)
        {
            const float px = (side ? -1 : 1) * (wing.x + x * c - y * s);
            const float py = wing.y + x * s + y * c;
            _lights[2*i+side].show(px, py, 1.1f, .84f, 0, pulse * .78f);
            _glints[2*i+side].star(px, py, 9 * pulse, pulse);
        }
    }
}

#include "UI/BowLimbs.h"

using namespace ax;
using namespace bow_motion;

void BowLimbs::init(Node* rotor)
{
    _body = Node::create();
    rotor->addChild(_body, 4);
    _echo = DrawNode::create();
    _body->addChild(_echo, -1);
    _arms[0].init(_body, -1);
    _arms[1].init(_body, 1);
    _center = Node::create();
    _body->addChild(_center, 4);
    _heart.init(_center, "oath-heart");
    _glint.init(_center, "oath-star", 1);
}

void BowLimbs::Half::init(Node* body, float sign)
{
    auto* mirror = Node::create();
    mirror->setScaleX(sign);
    body->addChild(mirror);
    _cord = Node::create();
    _arm = Node::create();
    mirror->addChild(_cord);
    mirror->addChild(_arm, 1);
    _string.init(_cord, "oath-string-0");
    _stringLight.init(_cord, "oath-string-1");
    _stringStar.init(_cord, "oath-star");
    _pulse.init(_cord, "oath-glow-ice");
    _behind.init(_arm, "oath-hinge-rear", 1);

    _slide = Node::create();
    _hinge = Node::create();
    _arm->addChild(_slide, 2);
    _slide->addChild(_hinge);
    _wood.init(_hinge, "oath-arm-0-14");
    _gilt.init(_hinge, "oath-arm-1-14", 1);
    _tip.init(_hinge, "oath-tip", 2);
    _tipLight.init(_hinge, "oath-star", 3);
    _glint.init(_hinge, "oath-star", 4);

    _inner.init(_arm, "oath-inner-0", 3);
    _heart.init(_arm, "oath-hinge-front", 4);
    _jointLight.init(_arm, "oath-star", 5);
    _latchHalo.init(_arm, "oath-glow-ice", 5);
    _latchLight.init(_arm, "oath-star", 6);
    _linkLight.init(_arm, "oath-star", 6);
}

void BowLimbs::Half::update(const Pose& v)
{
    // 图层先按原稿密度缩放，整侧再绕同一个弓心转动。弦心留在箭尾。
    _cord->setScale(v.sx, v.sy);
    _arm->setScale(v.sx, v.sy);
    _arm->setRotation(v.swing * degrees);
    const float dy = v.tipY - v.tail;
    const float span = std::hypot(v.tipX, dy), angle = std::atan2(dy, v.tipX);
    _string.show(0, v.tail, span * .01f, 1, angle);
    _stringLight.show(0, v.tail, span * .01f, 1, angle, v.open);
    const float u = cycle(v.time * .5f + .13f);
    const float wave = saturate(v.age / .19f);
    const bool released = wave < 1;
    const float portion = released ? wave : .91f - .82f * u;
    const float intensity = v.open * (released ? std::sin(pi * wave)
        : ease(.16f, 1, v.draw) * v.load * std::sin(pi * u));
    const float x = v.tipX * portion, y = v.tail + portion * dy;
    _pulse.show(x, y, 1, .27f, angle, intensity * .77f);
    _stringStar.star(x, y, released ? 4.4f : 3.6f, intensity);

    // 机架形态仍能弯曲。悬弓锁定各处榫口，弓梢跟随整臂转动。
    _slide->setPosition(v.hingeX + v.gap, -v.hingeY - v.drift);
    _slide->setScaleX(v.lever);
    _hinge->setRotation(v.tilt * degrees);
    const int frame = std::clamp(static_cast<int>(std::round(v.tip)) - 10, 0, 15);
    const float curve = v.tip / (10 + frame);
    _wood.frame("oath-arm-0-", frame);
    _gilt.frame("oath-arm-1-", frame);
    _wood.show(0, 0, 1, curve, 0, 1 - ease(.82f, 1, v.open));
    _gilt.show(0, 0, 1, curve, 0, v.open);
    _inner.frame("oath-inner-", v.open > .5f ? 1 : 0);
    _inner.show(0, 0, 1, 1, v.shoulder);
    const float show = ease(.08f, .92f, v.open);
    const float beat = .5f + .5f * std::cos((v.time - 1.88f) * pi);
    const float spark = std::sin(pi * saturate((v.age - .12f) / .26f));
    const float loose = 1 - v.rigid;
    _tip.show(39, v.tip, 1 / v.lever, .4f + show * (.569f + loose * (.06f * beat + .08f * spark - .03f)),
              .31f * v.rigid - .038f * v.follow * loose, show);
    _tipLight.star(39, v.tip, 8, show * spark);
    const float travel = saturate((v.age - .045f) / .223f);
    const float glintX = 2 + 37 * travel;
    _glint.star(glintX, v.gildedDepth(glintX / 39), 4.2f, show * std::sin(pi * travel));

    const float shot = impulse(v.age, 0, .05f, .31f);
    const float spread = .56f + .44f * v.open + .17f * shot * loose;
    const float cx = v.hingeX + 2 + v.gap / 2, cy = v.hingeY + v.drift / 2;
    const float c = std::cos(v.swing), s = std::sin(v.swing);
    const float jointX = cx * c - cy * s * v.sy / v.sx;
    const float jointY = cy * c + cx * s * v.sx / v.sy;
    const float room = v.tail + dy * jointX / std::max(.01f, v.tipX) - jointY;
    const float pendant = std::min(.73f + .27f * saturate(v.draw), saturate((room - 5.5f) / (19.82f * spread)));
    const float alpha = ease(.17f, .8f, v.open);
    _behind.show(cx, cy, spread, spread * (.62f + .38f * pendant), 0, ease(.01f, .55f, v.open));
    _heart.show(cx, cy, spread, spread, 0, alpha);
    _jointLight.star(cx, cy, 7.6f, alpha * (shot + .82f * flare(v.open, .38f, 1.035f)));

    const float latch = flare(v.p, .31f, .53f);
    const float latchX = v.hingeX * (34.f / 37), latchY = v.hingeY * (34.f / 37);
    _latchHalo.show(latchX, latchY, .7f, .5f, 0, .81f * latch * latch);
    _latchLight.star(latchX, latchY, 7.8f, latch * latch);
    const float link = flare(v.p, .01f, .235f);
    _linkLight.star(23.84f / v.sx, (1.38f + v.height) / v.sy, 4.8f, link * link * link);
}

void BowLimbs::update(const Pose& v)
{
    _body->setPositionY(v.height);
    _center->setScale(v.sx, v.sy);
    _echo->setScale(v.sx, v.sy);
    for (auto& half : _arms) half.update(v);
    _heart.show();
    _glint.star(-4, -6, 2.5f + 5 * v.flash, .9f);
    _echo->clear();
    const float recoil = impulse(v.age, .001f, .04f, .135f);
    if (recoil <= 0) return;
    const float lag = (78 - v.tail) * recoil;
    const float alpha = recoil * (.23f + .77f * v.open);
    for (int side : {-1, 1})
    {
        const Vec2 tip(side * v.tipX, -v.tipY);
        const Vec2 points[] = {tip, {0, -v.tail}, {0, -v.tail - lag}};
        _echo->drawSolidPoly(points, 3, Color4F(.4f, .96f, 1, alpha * .19f));
        for (float f : {.42f, .86f})
            _echo->drawSegment(tip, Vec2(0, -v.tail - f * lag), .6f, Color4F(.78f, 1, 1, alpha * .53f));
    }
}

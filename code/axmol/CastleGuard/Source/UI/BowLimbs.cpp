#include "UI/BowLimbs.h"

using namespace ax;
using namespace bow_motion;

void BowLimbs::init(Node* rotor)
{
    _body = Node::create();
    rotor->addChild(_body, 4);
    _string.init(_body);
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
    _arm = Node::create();
    mirror->addChild(_arm, 1);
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
    _arm->setScale(v.sx, v.sy);
    _arm->setRotation(v.swing * degrees);

    // 机架形态仍能弯曲。悬弓锁定各处榫口，弓梢跟随整臂转动。
    _slide->setPosition(v.hingeX + v.gap, -v.hingeY - v.drift);
    _slide->setScaleX(v.lever);
    _hinge->setRotation(v.tilt * degrees);
    // 两层沿用初始化时的反曲画稿。松弦和搭箭只改变弓臂姿态。
    _wood.show(0, 0, 1, 1, 0, 1 - ease(.82f, 1, v.open));
    _gilt.show(0, 0, 1, 1, 0, v.open);
    _inner.frame("oath-inner-", v.open > .5f ? 1 : 0);
    _inner.show(0, 0, 1, 1, v.shoulder);
    const float show = ease(.08f, .92f, v.open);
    const float beat = .5f + .5f * std::cos((v.time - 1.88f) * pi);
    const float spark = std::sin(pi * saturate((v.age - .12f) / .26f));
    const float loose = 1 - v.rigid;
    _tip.show(39, v.tip, 1 / v.lever, .4f + show * (.569f + loose * (.06f * beat + .08f * spark - .03f)),
              .10f * v.rigid - .038f * v.follow * loose, show);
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
    const float room = v.string.depth(jointX / v.tipX) - jointY;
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
    _linkLight.star(v.clampX, v.clampY, 4.8f, link * link * link);
}

void BowLimbs::update(const Pose& v)
{
    _body->setPositionY(v.height);
    _center->setScale(v.sx, v.sy);
    _string.update(v);
    for (auto& half : _arms) half.update(v);
    _heart.show();
    _glint.star(-4, -6, 2.5f + 5 * v.flash, .9f);
}

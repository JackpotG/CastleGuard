#include "UI/WatchIllustration.h"
#include "UI/KingdomArt.h"
#include <cmath>

using namespace ax;

void WatchIllustration::place(Node* parent, Vec2 center, int tier)
{
    auto* art = new WatchIllustration();
    if (!art->initWithTier(tier)) { delete art; return; }
    art->autorelease();
    art->setPosition(center);
    parent->addChild(art, 1);
}

bool WatchIllustration::initWithTier(int tier)
{
    if (!Node::init()) return false;
    _tier = tier;
    KingdomArt::place(this, "aura", 0, -14, -5)->setScale(1.08f, .61f);
    auto* dial = KingdomArt::place(this, "oath-dial-outer", 0, -10, -4);
    dial->setScale(.52f);
    dial->setOpacity(170);
    dial->runAction(RepeatForever::create(RotateBy::create(55, 360)));
    for (float side : {-1.f, 1.f})
    {
        auto* gear = KingdomArt::place(this, "cog", side*171, -19, -3);
        gear->setScale(.75f);
        gear->runAction(RepeatForever::create(RotateBy::create(13, side*360)));
        auto* small = KingdomArt::place(this, "cog", side*204, -31, -3);
        small->setScale(.46f);
        small->runAction(RepeatForever::create(RotateBy::create(8, -side*360)));
    }
    auto* assembly = Node::create();
    assembly->setScale(1.78f);
    addChild(assembly);
    _mount.init(assembly);
    _rotor = Node::create();
    assembly->addChild(_rotor, 4);
    _bow.init(_rotor);
    _bow.update(bow_motion::Pose::sample(0, 0, BowPose{}));
    update(0);
    scheduleUpdate();
    return true;
}

void WatchIllustration::update(float dt)
{
    _time = std::fmod(_time + dt, 24.f);
    const float turn = .115f * std::sin(_time * bow_motion::pi * .5f);
    _rotor->setRotation(AX_RADIANS_TO_DEGREES(turn));
    _mount.pose(1, _tier, turn, _time * 45);
}

#include "UI/OathMount.h"
#include "UI/KingdomArt.h"

#include <algorithm>
#include <cmath>

using namespace ax;

void OathMount::init(Node* parent)
{
    _hatch = KingdomArt::place(parent, "hatch-0");
    _linkage = Node::create();
    parent->addChild(_linkage, 1);
    _linkage->setCascadeOpacityEnabled(true);
    _gear = KingdomArt::place(_linkage, "cog", 0, -33.9f, 1);
    _gear->setScale(.32f);
    for (auto& link : _links)
    {
        link.strut = KingdomArt::place(_linkage, "arm");
        link.clamp = KingdomArt::place(_linkage, "joint", 0, 0, 1);
        link.wheel = KingdomArt::place(_linkage, "cog", 0, 0, 2);
    }
}

void OathMount::pose(float deployment, int tier, float turn, float spin, const bow_motion::Pose& bow)
{
    const int index = std::clamp(static_cast<int>(std::round(deployment * 28)), 0, 28);
    if (index != _frame)
    {
        _frame = index;
        KingdomArt::frame(_hatch, "hatch-" + std::to_string(index));
    }
    _linkage->setVisible(deployment >= .67f);
    _linkage->setOpacity(static_cast<uint8_t>(255 * std::clamp((deployment - .67f) / .09f, 0.f, 1.f)));
    if (!_linkage->isVisible()) return;
    const float t = std::clamp((deployment - .73f) / .24f, 0.f, 1.f);
    const float lock = t * t * (3 - 2 * t);
    _gear->setRotation(spin);
    // 夹爪在整臂悬起前已收回，只需把内臂挂点换算到弓座坐标。
    const Vec2 socket(bow.clampX * bow.sx, bow.height - bow.clampY * bow.sy);
    for (int i = 0; i < 2; ++i)
    {
        const float side = i == 0 ? -1.f : 1.f;
        auto& link = _links[i];
        const Vec2 hinge(side * (42 + 15 * lock) * .64f, (-35 + 17 * lock) * .64f);
        const Vec2 folded(side * 29 * .64f, -40 * .64f);
        const Vec2 latch = Vec2(side * socket.x, socket.y).rotateByAngle(Vec2::ZERO, -turn);
        const Vec2 destination = folded + (latch - folded) * lock;
        const Vec2 offset = destination - hinge;
        link.strut->setPosition(hinge);
        link.strut->setScale(offset.length() / 120.f, .216f);
        link.strut->setRotation(-AX_RADIANS_TO_DEGREES(std::atan2(offset.y, offset.x)));
        link.clamp->setPosition(destination);
        link.clamp->setScale(.235f);
        link.clamp->setRotation(AX_RADIANS_TO_DEGREES(turn));
        link.wheel->setVisible(tier >= 2);
        link.wheel->setScale(tier >= 4 ? .289f : .22f);
        link.wheel->setPosition(side * 34.56f, -32);
        link.wheel->setRotation(-side * spin);
    }
}

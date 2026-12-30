#include "UI/CityPerson.h"
#include "UI/KingdomArt.h"

#include <algorithm>
#include <cmath>

using namespace ax;
namespace
{
constexpr float PI = 3.14159265f;

Node* group(Node* parent, int z)
{
    auto* node = Node::create();
    node->setCascadeOpacityEnabled(true);
    node->setCascadeColorEnabled(true);
    parent->addChild(node, z);
    return node;
}

Sprite* piece(Node* parent, const std::string& key, float x = 0, float y = 0, int z = 0)
{
    return KingdomArt::place(parent, "home-" + key, x, y, z);
}
} // namespace

void CityPerson::init(Node* parent, Role job, int order, float scale, float phase)
{
    role = job;
    delay = phase;
    const bool guard = role == Role::Standard || role == Role::Sentinel;
    root = group(parent, order);
    if (role == Role::Child) scale *= .73f;
    root->setScale(scale);
    piece(root, "shade");
    left = piece(root, "boot", -5, 1, 1);
    right = piece(root, "boot", 4, 1, 1);
    body = group(root, 2);
    const bool teal = role == Role::Keeper || role == Role::Reader || role == Role::Greeter || role == Role::Lamplighter;
    const int index = guard ? 3 : teal ? 1 :
                      role == Role::Child || role == Role::Smith ? 2 : 0;
    const auto cloth = std::to_string(index);
    piece(body, "coat" + cloth);
    head = piece(body, "head" + cloth, 0, 24, 2);
    arm = piece(body, "arm" + cloth, -3, 22, 3);
    if (guard) item = piece(body, role == Role::Standard ? "flag0" : "spear", 0, 0, 1);
    if (role == Role::Smith) item = piece(body, "hammer", 0, 0, 4);
    if (role == Role::Reader) item = piece(body, "book", 0, 0, 1);
    if (role == Role::Carrier) item = piece(body, "basket", 0, 0, 4);
    if (role == Role::Lamplighter) item = piece(body, "lantern", 0, 0, 4);
}

void CityPerson::sortAtFoot()
{
    root->setLocalZOrder(static_cast<int>(std::round(-root->getPositionY() * 10)));
}

Vec2 CityPerson::lanternCenter(Node* district) const
{
    // 原稿的提柄是锚点，灯芯在下方 10 个设计单位。随手腕、身体及朝向一起变换。
    const auto anchor = item->getAnchorPointInPoints();
    Vec3 center(anchor.x, anchor.y - 10 / item->getScaleY(), 0);
    item->getNodeToParentTransform(district).transformPoint(&center);
    return {center.x, center.y};
}

void CityPerson::tint(Color3B color)
{
    root->setColor(color);
}

void CityPerson::pose(Vec2 foot, float facing, float t, float stride, float bow, float opacity, float turn)
{
    root->setVisible(opacity > 0);
    if (opacity <= 0) return;
    root->setOpacity(static_cast<uint8_t>(255 * opacity));
    root->setPosition(foot);
    root->setScaleX(facing * root->getScaleY());
    // 转身时先收脚、压低重心，换过朝向再站稳。脚下的影子始终留在路面。
    left->setPosition(-5 + 3.2f * stride + 3 * turn, 1 + std::max(0.f, 3 * stride) + 2 * turn);
    right->setPosition(4 - 3.2f * stride - 2 * turn, 1 + std::max(0.f, -3 * stride));
    const bool kneel = role == Role::Sentinel;
    const bool child = role == Role::Child;
    const bool greeting = child || role == Role::Greeter;
    const bool carrying = role == Role::Carrier || role == Role::Lamplighter;
    // 有负重的街坊稍提手里的物件，点头致意，避免弯腰时篮底和灯坠落进地面。
    const float lean = greeting ? -5 : kneel ? 17 : role == Role::Standard ? 9 :
                       role == Role::Smith ? 3 : carrying ? 8 : role == Role::Keeper ? 13 : 24;
    body->setRotation(lean * bow - stride * 2.3f);
    // 招手与跳跃各有节奏。起跳时双脚与身体同步离地，阴影仍落在街面。
    const float beat = greeting ? t * (1 + .12f * std::sin(delay * 11)) : t;
    const float phase = std::clamp(std::fmod(beat + delay, .84f) / .31f, 0.f, 1.f);
    const float hop = child ? 5 * 4 * phase * (1 - phase) * bow : 0;
    left->setPositionY(left->getPositionY() + hop);
    right->setPositionY(right->getPositionY() + hop);
    body->setPositionY(2 * std::abs(stride) - bow * (kneel ? 6 : 1) + hop - 1.6f * turn);
    head->setRotation((greeting || role == Role::Smith ? -6 : 16) * bow + 8 * turn);
    const float raised = greeting ? -39 + (child ? 27 : 14) * std::sin((child ? 13 : 8) * beat + delay * 9) :
                         role == Role::Carrier ? 6 : role == Role::Lamplighter ? -16 :
                         role == Role::Smith ? -22 : role == Role::Standard ? 7 : 23;
    const float rest = carrying || kneel ? 25 + 4 * stride - 8 * turn : 59 + 14 * stride + 14 * turn;
    const float hand = rest + (raised - rest) * bow;
    arm->setPositionX(-3 + (greeting || role == Role::Smith ? 9 * bow : 0));
    arm->setRotation(hand);
    if (item) carry(t, bow, stride, hand);
}

void CityPerson::carry(float t, float bow, float stride, float hand)
{
    if (role == Role::Standard)
    {
        const int frame = int((t + delay) * 14) % 8;
        if (frame != flagFrame)
        {
            flagFrame = frame;
            KingdomArt::frame(item, "home-flag" + std::to_string(frame));
        }
        // 等旗手分列至门洞两侧才展旗，回门时收拢。
        const float spread = std::abs(root->getPositionX() - 360);
        const float u = std::clamp((spread - 26) / 21, 0.f, 1.f);
        item->setScaleX((.16f + .84f * u * u * (3 - 2*u)) / 3);
    }
    const float angle = hand * PI / 180;
    item->setPosition(arm->getPositionX() + 13 * std::cos(angle), 22 - 13 * std::sin(angle));
    // 提灯与篮子受重力下垂，行礼时抵消身体前倾。矛尾也不能穿入地面。
    if (role == Role::Carrier || role == Role::Lamplighter)
    {
        item->setRotation(-body->getRotation() - 9 * stride);
        return;
    }
    if (role == Role::Sentinel)
    {
        // 矛尾随收步落地，跪下时手沿矛杆滑动，矛长固定。
        const float grip = 12 + 8 * bow;
        const float tilt = (-17 * bow + stride * 5) * PI / 180;
        item->setPosition(item->getPosition() + Vec2(std::sin(tilt), std::cos(tilt)) * grip);
    }
    const float dip = role == Role::Standard ? 29 * bow : role == Role::Sentinel ? -17 * bow :
                      role == Role::Smith ? 22 * bow : -12;
    item->setRotation(dip + stride * 5);
}

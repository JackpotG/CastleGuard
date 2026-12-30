#include "UI/CityWelcome.h"
#include "UI/KingdomArt.h"
#include "UI/KingdomDistrict.h"

#include <algorithm>
#include <cmath>

using namespace ax;

namespace
{
constexpr float PI = 3.14159265f;

float ease(float a, float b, float t)
{
    const float u = std::clamp((t - a) / (b - a), 0.f, 1.f);
    return u * u * (3 - 2 * u);
}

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

void CityWelcome::begin(Node* parent, const KingdomDistrict& district, CityStory story)
{
    clear();
    _story = story;
    _root = group(parent, 1);
    _halo = piece(_root, "halo", 360, -387);
    _seal = piece(_root, "seal", 360, -345, 2);
    honorGuard();
    neighbors(district);
    sample(0);
}

void CityWelcome::clear()
{
    if (_root) _root->removeFromParent();
    _root = nullptr;
    _halo = _seal = nullptr;
    _crowd.clear();
    _story = CityStory::None;
}

void CityWelcome::honorGuard()
{
    // 门洞前分列两班，白昼执旗，夜晚持矛。留出圣弓、关卡匾和大道中轴。
    for (float side : {-1.f, 1.f})
    {
        const auto front = _story == CityStory::Day ? Role::Standard : Role::Sentinel;
        placeResident(front, {360 + side * 22, -242}, {360 + side * 70, -421}, .23f, .95f, false);
        const auto rear = _story == CityStory::Twilight ? Role::Standard : Role::Sentinel;
        placeResident(rear, {360 + side * 16, -238}, {360 + side * 45, -307}, .71f, .82f, false);
    }
}

void CityWelcome::neighbors(const KingdomDistrict& district)
{
    using Place = KingdomDistrict::Place;
    for (const auto& entry : district.doors())
    {
        const auto door = entry.threshold;
        const float side = door.x < 360 ? 1.f : -1.f;
        const float depth = -door.y;
        // 窄巷和桥南的邻里在家门前行礼，河埠街的孩子可以跑到桥头。
        const bool riverside = depth > 810 && depth < 870;
        const bool nearBridge = riverside && std::abs(door.x - 360) < 125;
        const float delay = .16f + depth * .00062f + .18f * std::abs(std::sin(door.x));
        float scale = .65f + depth * .00029f;
        Vec2 walk{side * 7, -24};
        Role role = Role::Neighbor;
        const float fromCenter = std::abs(360 - door.x);
        switch (entry.place)
        {
        case Place::Workshop:
            role = Role::Smith;
            walk = {51, -6};
            scale = .98f;
            break;
        case Place::Tower:
            role = Role::Keeper;
            walk = {-65, -5};
            scale = .98f;
            break;
        case Place::Archive:
            role = Role::Reader;
            walk = {81, -21};
            break;
        case Place::Stall:
            role = Role::Keeper;
            walk = {side * 16, riverside ? -35.f : -20.f};
            break;
        case Place::Home:
            if (nearBridge)
            {
                role = _story == CityStory::Night ? Role::Sentinel : Role::Child;
                walk = {side * 72, -54};
            }
            else if (riverside)
            {
                const bool doorway = fromCenter < 201 || fromCenter > 300;
                role = doorway ? Role::Greeter : Role::Neighbor;
                walk = doorway ? Vec2{side * 3, -17} : Vec2{side * 14, -39};
            }
            else if (depth > 1000)
            {
                role = fromCenter < 290 ? Role::Child : Role::Neighbor;
                walk = {side * 11, -11};
            }
            else if (depth < 400) walk = {side * 31, -31};
            else if (depth > 600 && fromCenter < 135)
            {
                role = Role::Greeter;
                walk = {0, -17};
            }
            break;
        }
        // 夜里铺子歇业，桥头换成守夜人。
        if (_story == CityStory::Night && entry.place == Place::Stall) continue;
        placeResident(role, door, door + walk, delay, scale, entry.place == Place::Home);
    }
}

void CityWelcome::placeResident(Role role, Vec2 door, Vec2 destination, float delay, float scale, bool doorway)
{
    const bool guard = role == Role::Standard || role == Role::Sentinel;
    auto* root = group(_root, int(-destination.y));
    if (role == Role::Child) scale *= .73f;
    root->setScale((door.x < 360 ? 1.f : -1.f) * scale, scale);
    if (_story == CityStory::Night) root->setColor({190, 209, 249});
    if (_story == CityStory::Twilight) root->setColor({255, 222, 185});
    auto* entrance = doorway ? piece(_root, "entry", door.x, door.y, 1) : nullptr;
    if (entrance) entrance->setScale(.15f);
    piece(root, "shade");
    auto* left = piece(root, "boot", -5, 1, 1);
    auto* right = piece(root, "boot", 4, 1, 1);
    auto* body = group(root, 2);
    const int index = guard ? 3 : role == Role::Keeper || role == Role::Reader || role == Role::Greeter ? 1 :
                      role == Role::Child || role == Role::Smith ? 2 : 0;
    const auto cloth = std::to_string(index);
    piece(body, "coat" + cloth);
    auto* head = piece(body, "head" + cloth, 0, 24, 2);
    auto* arm = piece(body, "arm" + cloth, -3, 22, 3);
    Sprite* item = nullptr;
    if (guard) item = piece(body, role == Role::Standard ? "flag0" : "spear", 0, 0, 1);
    if (role == Role::Smith) item = piece(body, "hammer", 0, 0, 4);
    if (role == Role::Reader) item = piece(body, "book", 0, 0, 1);
    const float speed = (role == Role::Child || guard) ? 133.f : 90.f;
    const float walk = std::clamp((destination - door).length() / speed, .46f, 1.35f);
    _crowd.push_back({role, door, destination, delay, walk, root, body, head, arm, left, right, item, entrance});
}

void CityWelcome::Resident::perform(float t, CityStory greeting)
{
    const float enter = t - delay;
    const float leave = t - (4.03f + .29f * delay);
    const float distance = ease(0, walkTime, enter) - ease(0, walkTime, leave);
    if (entrance)
    {
        const float open = ease(-.19f, 0, enter) * (1 - ease(.22f, .5f, enter));
        const float close = ease(walkTime - .44f, walkTime - .18f, leave) * (1 - ease(walkTime, walkTime + .14f, leave));
        entrance->setOpacity(uint8_t(255 * (open + close)));
    }
    root->setVisible(distance > 0);
    if (!root->isVisible()) return;
    root->setOpacity(uint8_t(255 * ease(0, .28f, distance)));
    const Vec2 delta = destination - door;
    // 先迈下门槛，再转入街道。回屋沿原路倒序收场。
    const float arc = 4 * distance * (1 - distance);
    root->setPosition(door + delta * distance + Vec2(0, -std::min(12.f, std::abs(delta.x) * .24f) * arc));
    const float step = std::sin(distance * std::round(2 + delta.length() / 11) * PI);
    left->setPosition(-5 + 3.2f * step, 1 + std::max(0.f, 3 * step));
    right->setPosition(4 - 3.2f * step, 1 + std::max(0.f, -3 * step));
    const float procession = greeting == CityStory::Twilight ? 1.21f : .78f;
    const float start = std::max(delay + walkTime, .98f + delay * procession + .22f * std::sin(door.x));
    if (!item && std::abs(delta.x) > 22)
    {
        // 回家先在原地转向，脚步起落仍与返程位移同步。
        const float facing = (door.x < 360 ? 1 : -1) * (leave > -.07f ? -1 : 1);
        root->setScaleX(facing * root->getScaleY());
    }
    const float bow = ease(start, start + .48f, t) - ease(3.24f + .22f * delay, 3.94f, t);
    salute(t, bow, step);
}

void CityWelcome::Resident::salute(float t, float bow, float stride)
{
    const bool kneel = role == Role::Sentinel;
    const bool child = role == Role::Child;
    const bool greeting = child || role == Role::Greeter;
    const float lean = greeting ? -5 : kneel ? 17 : role == Role::Standard ? 9 :
                       role == Role::Smith ? 3 : role == Role::Keeper ? 13 : 24;
    body->setRotation(lean * bow - stride * 2.3f);
    // 孩子招手时轻轻跃起，双脚与身体同步离地，阴影仍落在街面。
    const float phase = std::clamp(std::fmod(t + delay, .84f) / .31f, 0.f, 1.f);
    const float hop = child ? 5 * 4 * phase * (1 - phase) * bow : 0;
    left->setPositionY(left->getPositionY() + hop);
    right->setPositionY(right->getPositionY() + hop);
    body->setPositionY(2 * std::abs(stride) - bow * (kneel ? 6 : 1) + hop);
    head->setRotation((greeting || role == Role::Smith ? -6 : 16) * bow);
    const float raised = greeting ? -39 + (child ? 27 : 14) * std::sin((child ? 13 : 8) * t + door.x) :
                         role == Role::Smith ? -22 : role == Role::Standard ? 7 : 23;
    const float hand = 59 + 11 * stride + (raised - 59) * bow;
    arm->setPositionX(-3 + (greeting || role == Role::Smith ? 9 * bow : 0));
    arm->setRotation(hand);
    if (item) carry(t, bow, stride, hand);
}

void CityWelcome::Resident::carry(float t, float bow, float stride, float hand)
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
        item->setScaleX((.16f + .84f * ease(26, 47, spread)) / 3);
    }
    const float angle = hand * PI / 180;
    item->setPosition(arm->getPositionX() + 13 * std::cos(angle), 22 - 13 * std::sin(angle));
    const float dip = role == Role::Standard ? 29 * bow : role == Role::Sentinel ? -17 * bow :
                      role == Role::Smith ? 22 * bow : -12;
    item->setRotation(dip + stride * 5);
}

void CityWelcome::insignia(float t)
{
    const float rise = ease(.32f, 1.46f, t);
    const float dim = 1 - ease(3.31f, 4.57f, t);
    _halo->setOpacity(uint8_t(245 * ease(.17f, .96f, t) * dim));
    _halo->setScale(.22f + rise * .16f);
    _seal->setOpacity(uint8_t(255 * rise * dim));
    _seal->setPositionY(-380 + 39 * rise + 2.8f * std::sin(t * 3));
    _seal->setScale(.20f + .158f * rise);
    if (_story == CityStory::Night) _halo->setColor({152, 238, 255});
}

void CityWelcome::sample(float t)
{
    if (!_root) return;
    insignia(t);
    for (auto& person : _crowd) person.perform(t, _story);
}

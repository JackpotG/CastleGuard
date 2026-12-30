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
        // 各家听见钟声后开门有快有慢。取固定门址做偏移，重播时保持相同的先后次序。
        const float delay = .32f + depth * .00062f + .26f * std::sin(.16f * door.x - .051f * depth);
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
        // 西侧河埠的住户和摊主止步于门阶，留出沿河通道。提篮人可以在任意路段收步。
        if (riverside && !nearBridge && door.x < 360) walk.y = depth - 848;
        placeResident(role, door, door + walk, delay, scale, entry.place == Place::Home);
    }
}

void CityWelcome::placeResident(Role role, Vec2 door, Vec2 destination, float delay, float scale, bool doorway)
{
    const bool guard = role == Role::Standard || role == Role::Sentinel;
    auto* entrance = doorway ? piece(_root, "entry", door.x, door.y, 1) : nullptr;
    if (entrance) entrance->setScale(.15f);
    const float speed = (role == Role::Child || guard) ? 133.f : 90.f;
    const float pace = guard ? 1.f : 1.f + .15f * std::sin(door.x);
    const float walk = std::clamp((destination - door).length() / speed, .46f, 1.35f) * pace;
    // 出门早的住户也会多留一会。给回程和关门留足时间，城门仪仗保持齐步。
    const float linger = guard ? 0 : .25f + .30f * std::sin(.051f * door.x - .13f * door.y);
    const float departure = std::min(4.03f + .29f * delay + linger, duration - walk - .18f);
    const bool turn = !guard && role != Role::Smith && role != Role::Reader && std::abs(destination.x - door.x) > 22;
    _crowd.push_back({{}, door, destination, delay, walk, departure, entrance, turn});
    auto& person = _crowd.back().person;
    person.init(_root, role, int(-destination.y), scale, delay);
    if (_story == CityStory::Night) person.tint({190,209,249});
    if (_story == CityStory::Twilight) person.tint({255,222,185});
}

void CityWelcome::Resident::perform(float t, CityStory greeting)
{
    const float enter = t - delay;
    const float leave = t - departure;
    const float distance = ease(0, walkTime, enter) - ease(0, walkTime, leave);
    if (entrance)
    {
        const float open = ease(-.19f, 0, enter) * (1 - ease(.22f, .5f, enter));
        const float close = ease(walkTime - .44f, walkTime - .18f, leave) * (1 - ease(walkTime, walkTime + .14f, leave));
        entrance->setOpacity(uint8_t(255 * (open + close)));
    }
    const Vec2 delta = destination - door;
    const float arc = 4 * distance * (1 - distance);
    const Vec2 foot = door + delta * distance + Vec2(0, -std::min(12.f, std::abs(delta.x) * .24f) * arc);
    const float step = std::sin(distance * std::round(2 + delta.length() / 11) * PI);
    const float procession = greeting == CityStory::Twilight ? 1.21f : .78f;
    const float start = std::max(delay + walkTime, .98f + delay * procession + .22f * std::sin(door.x));
    const float facing = (door.x < 360 ? 1 : -1) * (turnHome && leave > -.07f ? -1 : 1);
    const float bow = ease(start, start + .48f, t) - ease(3.24f + .22f * delay, 3.94f, t);
    person.pose(foot, facing, t, step, bow, ease(0, .28f, distance));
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

#include "UI/CityStreetLife.h"
#include "UI/KingdomArt.h"

#include <algorithm>
#include <cmath>
#include <utility>

using namespace ax;
namespace
{
float ease(float u)
{
    u = std::clamp(u, 0.f, 1.f);
    return u * u * (3 - 2 * u);
}

float approach(float value, float target, float amount)
{
    return value + std::clamp(target - value, -amount, amount);
}
}

StreetWalk::StreetWalk(std::vector<Vec2> path, float speed, float rest, float start)
    : _path(std::move(path)), _speed(speed), _rest(rest), _clock(start)
{
    // 画稿向下为正。初始位置直接落在行程中，各人沿途听到钟声的时间略有不同。
    for (auto& point : _path) point.y = -point.y;
    for (size_t i = 1; i < _path.size(); ++i) _length += _path[i-1].distance(_path[i]);
    move(start);
    _delay = .12f - foot().y * .00056f;
}

Vec2 StreetWalk::foot() const
{
    const auto& a = _path[_from];
    const auto& b = _path[_from + _direction];
    return a + (b - a).getNormalized() * _distance;
}

float StreetWalk::facing() const
{
    if (_attention > .06f) return foot().x < 360 ? 1.f : -1.f;
    const bool right = _path[_from + _direction].x > _path[_from].x;
    // 到站先停一下再转身，避免脚还在迈步就反向。
    return right != (_pause > _rest * .45f) ? 1.f : -1.f;
}

float StreetWalk::stride() const
{
    // 一趟恰好走完整步，抵达时两脚着地。
    const float angle = std::round(_length / 9.8f) * 3.14159265f * (_travel / _length);
    return _pause > 0 ? 0.f : std::sin(angle) * _speedRatio;
}

float StreetWalk::salute() const
{
    return ease((_attention - .1f) / .9f);
}

void StreetWalk::move(float dt)
{
    while (dt > 0)
    {
        const float wait = std::min(dt, _pause);
        dt -= wait;
        _pause -= wait;
        if (dt <= 0) return;
        const int next = _from + _direction;
        const float remaining = _path[_from].distance(_path[next]) - _distance;
        const float step = std::min(remaining, dt * _speed);
        _distance += step;
        _travel += step;
        if (step < remaining) return;
        dt -= step / _speed;
        _from = next;
        _distance = 0;
        if (_from == 0 || _from + 1 == int(_path.size()))
        {
            _direction = -_direction;
            _pause = _rest;
            _travel = 0;
        }
    }
}

void StreetWalk::advance(float dt, float greetingTime)
{
    if (dt <= 0) return;
    _clock += dt;
    // 门卫先听见钟声，桥南稍迟。中途开窗时外层时钟暂停，回来从当前姿势收礼。
    const bool responding = greetingTime >= _delay && greetingTime < 3.36f + .56f * _delay;
    if (!responding || _speedRatio == 0)
        _attention = approach(_attention, responding ? 1.f : 0.f, dt / .5f);
    const float before = _speedRatio;
    _speedRatio = approach(before, responding || _attention > 0 ? 0.f : 1.f, dt / .28f);
    move(dt * (before + _speedRatio) * .5f);
}

void CityStreetLife::init(Node* street, Node* lights)
{
    using Role = CityPerson::Role;
    const auto add = [&](Role role, Shift shift, float size, float speed, float rest, float start,
                         std::vector<Vec2> path) {
        _walkers.push_back({StreetWalk(std::move(path), speed, rest, start), {}, shift});
        auto& walker = _walkers.back();
        walker.person.init(street, role, 0, size, start);
        // 人和提灯遵守街巷遮挡，只有灯芯的暖光叠在天色上方。
        if (role == Role::Lamplighter)
        {
            walker.glow = KingdomArt::place(lights, "lantern-glow", 0, 0, 2);
            walker.glow->setScale(walker.glow->getScale() * size);
            walker.glow->setVisible(false);
        }
    };
    // 大道东侧避开归城车队，桥卫在桥面内折返，桥头留给出门迎接的孩子。
    add(Role::Sentinel, Shift::Always, .68f, 35, 1.6f, 1.35f, {{405,598},{397,542},{389,455}});
    add(Role::Sentinel, Shift::Always, .78f, 32, 1.35f, 1.86f, {{316,1074},{327,1015},{333,945}});
    add(Role::Reader, Shift::UntilNight, .69f, 26, 2.8f, 4.2f, {{181,723},{230,708},{254,658},{302,612},{329,580}});
    add(Role::Carrier, Shift::UntilNight, .71f, 36, 1.8f, 4.35f, {{62,881},{162,877},{272,879}});
    add(Role::Child, Shift::UntilNight, .78f, 49, 1.1f, 1.26f,
        {{438,1057},{490,1039},{545,1045},{568,1058},{594,1097},{630,1114},{601,1155},{549,1175},{445,1175}});
    // 晨昏与夜间由点灯人照看东街和花园。
    for (const bool lit : {false,true})
    {
        const auto shift = lit ? Shift::Lamplight : Shift::DayOnly;
        add(lit ? Role::Lamplighter : Role::Greeter, shift, .72f, 28, 2.2f, 3.81f,
            {{635,725},{606,721},{563,713},{527,710},{480,716}});
        add(lit ? Role::Lamplighter : Role::Neighbor, shift, .78f, 30, 1.6f, 2.8f,
            {{150,1058},{168,1046},{232,1039},{275,1051}});
    }
}

void CityStreetLife::advance(float dt, CityTime period, float greetingTime, uint8_t prayer)
{
    const bool lit = period != CityTime::Day;
    for (auto& walker : _walkers)
    {
        const bool working = walker.shift == Shift::Always ||
                             (walker.shift == Shift::Lamplight && lit) ||
                             (walker.shift == Shift::DayOnly && !lit) ||
                             (walker.shift == Shift::UntilNight && period != CityTime::Night);
        const float target = working ? 1.f : 0.f;
        walker.visibility = walker.visibility < 0 ? target : approach(walker.visibility, target, dt * 1.4f);
        auto& route = walker.route;
        route.advance(dt, greetingTime);
        walker.person.pose(route.foot(), route.facing(), route.clock(), route.stride(), route.salute(),
                           walker.visibility);
        if (walker.visibility > 0) walker.person.sortAtFoot();
        if (auto* glow = walker.glow)
        {
            glow->setVisible(walker.visibility > 0 && prayer < 255);
            if (!glow->isVisible()) continue;
            glow->setPosition(walker.person.lanternCenter(glow->getParent()));
            const float pulse = .85f + .07f * std::sin(route.clock() * 5);
            glow->setOpacity(static_cast<uint8_t>((255 - prayer) * walker.visibility * pulse));
        }
    }
}

#include "UI/CityStreetLife.h"
#include "UI/KingdomArt.h"

#include <algorithm>
#include <chrono>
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

StreetWalk::Start StreetWalk::Start::pick(std::minstd_rand& city, const Start* partner)
{
    // 对岸和两处岗哨的路线起点相反。让一人走得更远，另一人距折返还差一段。
    float low = .12f, high = .84f;
    if (partner)
    {
        if (partner->progress < .48f) low = partner->progress + .28f;
        else high = partner->progress - .28f;
    }
    const float u = static_cast<float>(city()) / static_cast<float>(std::minstd_rand::max());
    const bool returning = partner ? partner->returning : (city() & 1) != 0;
    return {low + (high - low) * u, returning, static_cast<unsigned>(city())};
}

StreetWalk::StreetWalk(std::vector<Vec2> path, float speed, float rest, Start start, CityPerson::Role role)
    : _path(std::move(path)), _role(role), _rhythm(start.seed), _speed(speed), _rest(rest)
{
    for (auto& point : _path) point.y = -point.y;
    _distance.push_back(0);
    for (size_t i = 1; i < _path.size(); ++i)
        _distance.push_back(_distance.back() + _path[i-1].distance(_path[i]));
    const int last = static_cast<int>(_path.size()) - 1;
    plan(start.returning ? last : 0, start.returning ? -1 : 1, false);
    // 首帧沿日常路线采样，脚步、手持物和迎神位置同时就位。
    _elapsed = _clock = start.progress * _leg.duration;
    sampleStep();
    _delay = .12f - _foot.y * .00056f;
}

float StreetWalk::variation()
{
    return static_cast<float>(_rhythm()) / static_cast<float>(std::minstd_rand::max());
}

void StreetWalk::plan(int from, int direction, bool allowStopover)
{
    using Role = CityPerson::Role;
    const bool patrol = _role == Role::Sentinel;
    const bool child = _role == Role::Child;
    const int last = static_cast<int>(_path.size()) - 1;
    int to = direction > 0 ? last : 0;
    // 街坊有时在沿途的摊位、路灯或小院前停一下。巡卫巡完全程，孩子一口气跑过花园。
    if (allowStopover && last > 1 && !patrol && !child && variation() < .46f)
        to = (last + 1) / 2;

    const float length = std::abs(_distance[to] - _distance[from]);
    const float speed = _speed * (1 - (patrol ? .09f : .22f) * variation());
    const float ramp = std::min(length / speed, (child ? .16f : .32f) + .20f * variation());
    const float step = (child ? 8.f : patrol ? 11.f : _role == Role::Neighbor ? 8.6f : 10.f)
                       * (.90f + .2f * variation());
    // 起步和刹步各用一段匀加速的时间，两个半程合计多用一个 ramp。
    _leg = {from, to, speed, ramp, length / speed + ramp, std::max(1.f, std::round(length / step))};
    _elapsed = 0;
}

void StreetWalk::sampleStep()
{
    const float remaining = _leg.duration - _elapsed;
    const float length = std::abs(_distance[_leg.to] - _distance[_leg.from]);
    const auto rampDistance = [&](float t) { return .5f * _leg.speed * t * t / _leg.ramp; };
    const float traveled = _elapsed < _leg.ramp ? rampDistance(_elapsed) :
                           remaining < _leg.ramp ? length - rampDistance(remaining) :
                           _leg.speed * (_elapsed - .5f * _leg.ramp);
    const int direction = _leg.to > _leg.from ? 1 : -1;
    const float at = _distance[_leg.from] + direction * traveled;
    int i = _leg.from;
    while (i + direction != _leg.to && direction * (at - _distance[i + direction]) > 0)
        i += direction;
    const int next = i + direction;
    _foot = _path[i].lerp(_path[next], (at - _distance[i]) / (_distance[next] - _distance[i]));
    _heading = _path[next].x > _path[i].x ? 1.f : -1.f;
    _step = std::sin(3.14159265f * _leg.steps * (traveled / length));
}

void StreetWalk::arrive()
{
    const int stop = _leg.to;
    const bool end = stop == 0 || stop == static_cast<int>(_path.size()) - 1;
    _pause = end ? _rest * (.55f + 1.05f * variation()) : .75f + 1.45f * variation();
    // 有人到站先回身，有人看过路边再转身。途中小停保持原朝向。
    _turnLead = end ? .21f + (_pause - .42f) * variation() : -1.f;
    const int direction = _leg.to > _leg.from ? 1 : -1;
    plan(stop, end ? -direction : direction, end);
    sampleStep();
}

float StreetWalk::facing() const
{
    if (_attention > .06f) return _foot.x < 360 ? 1.f : -1.f;
    return _turnLead >= 0 && _pause > _turnLead ? -_heading : _heading;
}

float StreetWalk::turn() const
{
    if (_pause <= 0 || _turnLead < 0) return 0;
    return ease(1 - std::abs(_pause - _turnLead) / .21f) * _speedRatio;
}

float StreetWalk::stride() const
{
    return _step * _speedRatio;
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
        const float left = _leg.duration - _elapsed;
        if (dt < left)
        {
            _elapsed += dt;
            sampleStep();
            return;
        }
        dt -= left;
        arrive();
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
    using Start = StreetWalk::Start;
    // 只在新建街区时抽取一次。冷启动取当前时间，同一进程里即使连续重建也有不同的序列。
    static std::minstd_rand city(static_cast<unsigned>(std::chrono::system_clock::now().time_since_epoch().count()));
    const auto add = [&](Role role, Shift shift, float size, float speed, float rest, Start start,
                         std::vector<Vec2> path) {
        _walkers.push_back({StreetWalk(std::move(path), speed, rest, start, role), {}, shift});
        auto& walker = _walkers.back();
        walker.person.init(street, role, 0, size, walker.route.clock());
        // 人和提灯遵守街巷遮挡，只有灯芯的暖光叠在天色上方。
        if (role == Role::Lamplighter)
        {
            walker.glow = KingdomArt::place(lights, "lantern-glow", 0, 0, 2);
            walker.glow->setScale(walker.glow->getScale() * size);
            walker.glow->setVisible(false);
        }
    };
    // 大道东侧避开归城车队，桥卫在桥面内折返，桥头留给出门迎接的孩子。
    const auto gate = Start::pick(city);
    const auto north = Start::pick(city);
    add(Role::Sentinel, Shift::Always, .68f, 30, 2.05f, gate, {{389,455},{397,542},{405,598}});
    add(Role::Sentinel, Shift::Always, .78f, 32, 1.35f, Start::pick(city, &gate), {{316,1074},{327,1015},{333,945}});
    add(Role::Reader, Shift::UntilNight, .69f, 26, 2.8f, Start::pick(city), {{181,723},{230,708},{254,658},{302,612},{329,580}});
    add(Role::Carrier, Shift::UntilNight, .71f, 39, 1.8f, north, {{62,889},{162,885},{272,887}});
    add(Role::Child, Shift::UntilNight, .78f, 49, 1.1f, Start::pick(city),
        {{438,1057},{490,1039},{545,1045},{568,1058},{594,1097},{630,1114},{601,1155},{549,1175},{445,1175}});
    // 晨昏与夜间由点灯人照看东街和花园。
    const auto east = Start::pick(city);
    const auto south = Start::pick(city, &north);
    for (const bool lit : {false,true})
    {
        const auto shift = lit ? Shift::Lamplight : Shift::DayOnly;
        add(lit ? Role::Lamplighter : Role::Greeter, shift, .72f, 28, 2.2f, east,
            {{635,725},{606,721},{563,713},{527,710},{480,716}});
        add(lit ? Role::Lamplighter : Role::Neighbor, shift, .78f, 23, 2.35f, south,
            {{275,1051},{232,1039},{168,1046},{150,1058}});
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
                           walker.visibility, route.turn());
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

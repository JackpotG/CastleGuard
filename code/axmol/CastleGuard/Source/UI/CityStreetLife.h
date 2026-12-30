#pragma once

#include "UI/CityPerson.h"
#include "UI/CityTime.h"

#include <random>
#include <vector>

// 在两个停留点间按路程采样脚步。迎接只调节行程时钟，收礼后继续同一趟。
class StreetWalk
{
public:
    struct Start
    {
        float progress;
        bool returning;
        unsigned seed;
        static Start pick(std::minstd_rand& city, const Start* partner = nullptr);
    };
    StreetWalk(std::vector<ax::Vec2> path, float speed, float rest, Start start, CityPerson::Role role);
    void advance(float dt, float greetingTime);
    ax::Vec2 foot() const { return _foot; }
    float facing() const;
    float turn() const;
    float salute() const;
    float stride() const;
    float clock() const { return _clock; }

private:
    struct Leg
    {
        int from, to;
        float speed, ramp, duration, steps;
    };
    void plan(int from, int direction, bool allowStopover);
    void sampleStep();
    void arrive();
    void move(float dt);
    float variation();

    std::vector<ax::Vec2> _path;
    std::vector<float> _distance;
    CityPerson::Role _role;
    std::minstd_rand _rhythm;
    Leg _leg{};
    ax::Vec2 _foot;
    float _speed, _rest, _clock;
    float _elapsed = 0, _step = 0, _heading = 1, _pause = 0, _turnLead = -1;
    float _speedRatio = 1, _attention = 0, _delay = 0;
};

class CityStreetLife
{
public:
    void init(ax::Node* street, ax::Node* lights);
    void advance(float dt, CityTime period, float greetingTime, uint8_t prayer);

private:
    enum class Shift { Always, UntilNight, DayOnly, Lamplight };
    struct Walker
    {
        StreetWalk route;
        CityPerson person;
        Shift shift;
        float visibility = -1;
        ax::Sprite* glow = nullptr;
    };
    std::vector<Walker> _walkers;
};

#pragma once

#include "UI/CityPerson.h"
#include "UI/CityTime.h"

#include <vector>

// 一条折线路段按实走距离驱动脚步。行礼与收礼只改变步速，不丢弃路段和方向。
class StreetWalk
{
public:
    StreetWalk(std::vector<ax::Vec2> path, float speed, float rest, float start);
    void advance(float dt, float greetingTime);
    ax::Vec2 foot() const;
    float facing() const;
    float salute() const;
    float stride() const;
    float clock() const { return _clock; }

private:
    std::vector<ax::Vec2> _path;
    float _speed, _rest;
    int _from = 0, _direction = 1;
    float _distance = 0, _pause = 0, _travel = 0, _clock = 0;
    float _speedRatio = 1, _attention = 0;
    float _delay = 0, _length = 0;
    void move(float dt);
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

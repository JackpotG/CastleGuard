#pragma once

#include "axmol.h"

class ContinuousFireGesture
{
public:
    bool begin(int touchId, const ax::Vec2& target);
    void move(int touchId, const ax::Vec2& target);
    void stop(int touchId = -1);
    float dragDistance() const { return (_target - _start).length(); }
    bool recordVolley() { return ++_volleys > 1; }
    bool active() const { return _active; }
    int touchId() const { return _touchId; }
    const ax::Vec2& target() const { return _target; }

private:
    bool _active = false;
    int _touchId = -1;
    int _volleys = 0;
    ax::Vec2 _start;
    ax::Vec2 _target = ax::Vec2::ZERO;
};

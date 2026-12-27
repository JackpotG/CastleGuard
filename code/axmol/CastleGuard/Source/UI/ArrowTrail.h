#pragma once

#include "UI/BowPart.h"

// 箭镞和尾羽各自切开的气流，归属在成功发射时确定。
class ArrowTrail
{
public:
    void launch(ax::Node* arrow, bool divine, int count, float interval);
    void advance(float age, float length);
    void hide();

private:
    BowPart _air, _feather, _glow;
    bool _initialized = false, _divine = false;
    float _weight = 1;
};

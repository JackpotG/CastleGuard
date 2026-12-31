#include "UI/StarReveal.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace star_reveal
{
Pose poseAt(float u)
{
    constexpr float PI = 3.14159265f;
    Pose pose;
    if (u < 0)
    {
        pose.scale = FROM_SCALE;
        pose.alpha = 0;
        return pose;
    }
    if (u < FALL)
    {
        // 越落越快：位置用平方曲线，显形比落下更早完成。
        const float k = u / FALL;
        pose.scale = FROM_SCALE + (1.f - FROM_SCALE) * k * k;
        pose.alpha = std::min(1.f, u / .07f);
        return pose;
    }
    const float v = u - FALL;
    pose.tag = true;
    if (v < REBOUND) pose.scale = 1.f + PULSE * std::sin(PI * v / REBOUND);
    if (v < EFFECT) pose.halo = pose.burst = v / EFFECT;
    return pose;
}

void Timeline::begin(std::vector<bool> isNew)
{
    _start.assign(isNew.size(), -1.f);
    _landed.clear();
    _time = _length = 0;
    int order = 0;
    for (std::size_t i = 0; i < isNew.size(); ++i)
    {
        if (!isNew[i]) continue;
        _start[i] = LEAD + STEP * float(order++);
        _length = std::max(_length, _start[i] + FALL + std::max(REBOUND, EFFECT));
    }
}

void Timeline::advance(float dt)
{
    if (dt <= 0 || done()) return;
    const float before = _time;
    _time = std::min(_time + dt, _length);
    for (std::size_t i = 0; i < _start.size(); ++i)
    {
        if (_start[i] < 0) continue;
        const float landing = _start[i] + FALL;
        if (before < landing && landing <= _time) _landed.push_back(i);
    }
}

void Timeline::finish()
{
    _time = _length;
    _landed.clear();
}

Pose Timeline::pose(std::size_t slot) const
{
    if (slot >= _start.size() || _start[slot] < 0) return {};  // 保留或没拿到的星：静态终态，不带“新”标记
    return poseAt(_time - _start[slot]);
}

std::vector<std::size_t> Timeline::takeLanded()
{
    return std::exchange(_landed, {});
}
}  // namespace star_reveal

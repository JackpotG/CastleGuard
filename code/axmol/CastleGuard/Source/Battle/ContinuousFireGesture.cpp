#include "Battle/ContinuousFireGesture.h"

bool ContinuousFireGesture::begin(int touchId, const ax::Vec2& target)
{
    if (_active) return false;
    _active = true;
    _touchId = touchId;
    _start = _target = target;
    _volleys = 0;
    AXLOGD("[ContinuousFire] hold started: touchId={}, target=({:.1f}, {:.1f})",
           _touchId, _target.x, _target.y);
    return true;
}

void ContinuousFireGesture::move(int touchId, const ax::Vec2& target)
{
    if (_active && _touchId == touchId) _target = target;
}

void ContinuousFireGesture::stop(int touchId)
{
    if (!_active || (touchId >= 0 && touchId != _touchId)) return;
    AXLOGD("[ContinuousFire] hold stopped: touchId={}", _touchId);
    _active = false;
    _touchId = -1;
}

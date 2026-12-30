#pragma once

#include "Battle/SkillResources.h"

// 选中法术与按住落点是两个阶段。只有选中成功才允许场景中断射箭、接管圣弓。
class SkillAimGesture
{
public:
    enum class Selection { Selected, Cancelled, Unavailable, CoolingDown, NotEnoughMana };

    Selection select(int slot, bool available, const SkillResources& resources, float costMultiplier)
    {
        if (!available || slot < 0 || slot >= SkillResources::COUNT) return Selection::Unavailable;
        if (slot == _slot)
        {
            reset();
            return Selection::Cancelled;
        }
        switch (resources.availability(slot, costMultiplier))
        {
        case SkillResources::Availability::CoolingDown: return Selection::CoolingDown;
        case SkillResources::Availability::NotEnoughMana: return Selection::NotEnoughMana;
        case SkillResources::Availability::Ready:
            _slot = slot;
            _touchId = -1; // 切换法术必须重新选点，旧手指抬起不能施放新法术。
            return Selection::Selected;
        }
        return Selection::Unavailable;
    }

    bool active() const { return _slot >= 0; }
    int slot() const { return _slot; }
    bool begin(int touchId)
    {
        if (!active() || _touchId >= 0 || touchId < 0) return false;
        _touchId = touchId;
        return true;
    }
    bool tracks(int touchId) const { return _touchId >= 0 && _touchId == touchId; }
    bool end(int touchId)
    {
        if (!tracks(touchId)) return false;
        _touchId = -1;
        return true;
    }
    void reset() { _slot = _touchId = -1; }

private:
    int _slot = -1;
    int _touchId = -1;
};

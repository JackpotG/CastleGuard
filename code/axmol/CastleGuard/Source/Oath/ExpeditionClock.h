#pragma once
#include <algorithm>
#include <cstdint>

namespace oath
{
// Integer milliseconds avoid losing elapsed time at every stage boundary.
class ExpeditionClock
{
public:
    static constexpr int STEP_MS = 25;
    // 只消费目标时刻之前的完整步。离线截止由归来战报确定，不能滑动起点跳过前半段。
    void resume(int64_t start, int64_t now, int regroupSeconds = 0)
    {
        _cursor = std::min(start, now);
        _battleAt = _cursor + int64_t(regroupSeconds) * 1000;
    }
    void postpone(int64_t delay)
    {
        _cursor += delay;
        _battleAt += delay;
    }
    bool regrouping() const { return _cursor < _battleAt; }
    // 没有怪物与飞行物时才可以直接走到集结完成。到点后只把剩余时间交给战斗。
    bool finishRegroup(int64_t target)
    {
        if (!regrouping()) return false;
        _cursor = std::clamp(target, _cursor, _battleAt);
        return !regrouping();
    }
    int remainingSeconds() const { return regrouping() ? int((_battleAt - _cursor + 999) / 1000) : 0; }
    int elapsedSeconds() const { return int(std::max<int64_t>(0, _cursor - _battleAt) / 1000); }
    int steps(int64_t target) const
    {
        if (regrouping()) return 0;
        return int(std::clamp<int64_t>((target - _cursor) / STEP_MS, 0, 64));
    }
    void suspend() { _suspended = true; }
    bool suspended() const { return _suspended; }
    bool wake()
    {
        if (!_suspended) return false;
        _suspended = false;
        return true;
    }
    int64_t tick() { return _cursor += STEP_MS; }
    int64_t cursor() const { return _cursor; }
private:
    int64_t _cursor = 0, _battleAt = 0;
    bool _suspended = false;
};
}

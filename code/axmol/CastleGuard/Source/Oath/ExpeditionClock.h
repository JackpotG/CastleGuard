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
    void resume(int64_t start, int64_t now, int minutes)
    {
        _cursor = std::clamp(start, now - int64_t(minutes) * 60000, now);
        _limit = int64_t(minutes) * 60000;
    }
    int steps(int64_t now)
    {
        _cursor = std::max(_cursor, now - _limit);
        return int(std::clamp<int64_t>((now - _cursor) / STEP_MS, 0, 64));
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
    int64_t _cursor = 0, _limit = 0;
    bool _suspended = false;
};
}

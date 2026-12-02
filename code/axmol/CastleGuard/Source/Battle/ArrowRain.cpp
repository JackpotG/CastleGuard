#include "Battle/ArrowRain.h"

#include <cmath>
#include <cstdlib>

namespace
{
constexpr int STRIKES = 10;
constexpr float INTERVAL = 0.15f;
}

void ArrowRain::schedule(const ax::Vec2& center)
{
    for (int index = 0; index < STRIKES; ++index)
    {
        const float angle = static_cast<float>(rand()) / RAND_MAX * 6.2832f;
        const float distance = static_cast<float>(rand()) / RAND_MAX * AREA_RADIUS;
        _pending.push_back({index * INTERVAL,
                            center + ax::Vec2(cosf(angle) * distance, sinf(angle) * distance)});
    }
}

void ArrowRain::update(float delta, const std::function<void(const ax::Vec2&)>& onImpact)
{
    for (size_t index = 0; index < _pending.size();)
    {
        auto& strike = _pending[index];
        strike.delay -= delta;
        if (strike.delay > 0.0f)
        {
            ++index;
            continue;
        }
        onImpact(strike.position);
        _pending.erase(_pending.begin() + index);
    }
}

void ArrowRain::clear()
{
    _pending.clear();
}

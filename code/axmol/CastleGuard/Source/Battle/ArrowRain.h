#pragma once

#include "axmol.h"

#include <functional>
#include <vector>

class ArrowRain
{
public:
    static constexpr float AREA_RADIUS = 100.0f;
    static constexpr float HIT_RADIUS = 26.0f;

    void schedule(const ax::Vec2& center);
    void update(float delta, const std::function<void(const ax::Vec2&)>& onImpact);
    void clear();
    std::size_t pendingCount() const { return _pending.size(); }

private:
    struct Strike
    {
        float delay;
        ax::Vec2 position;
    };
    std::vector<Strike> _pending;
};

#pragma once

#include <ctime>
#include <optional>

// 天色由王城持有。迎接、祈愿等短演出结束时不复位。跨时段只更新天色，不再触发欢迎。
enum class CityTime { Dawn, Day, Dusk, Night };
constexpr CityTime cityTimeAt(int hour)
{
    if (hour < 5 || hour >= 20) return CityTime::Night;
    if (hour < 8) return CityTime::Dawn;
    if (hour >= 17) return CityTime::Dusk;
    return CityTime::Day;
}

class CityClock
{
public:
    CityTime period() const { return _period; }
    void follow(std::optional<CityTime> preview)
    {
        _preview = preview;
        _last = 0;
    }
    bool sample(std::time_t now)
    {
        if (_last == now) return false;
        _last = now;
        const auto* local = std::localtime(&now);
        const auto next = _preview.value_or(cityTimeAt(local ? local->tm_hour : 12));
        const bool changed = next != _period;
        _period = next;
        return changed;
    }

private:
    CityTime _period = CityTime::Day;
    std::optional<CityTime> _preview;
    std::time_t _last = 0;
};

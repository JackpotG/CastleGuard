#pragma once

// 存档中的值是下一场的命令。城头只展示已经送达的姿态，面板重绘不参与传令。
class CityBowOrder
{
public:
    struct Pose
    {
        int tier = 0;
        bool mounted = false;
    };
    static constexpr float launch = .20f;
    static constexpr float flight = 1.04f;
    static constexpr float arrival = launch + flight;

    void reset(int tier, bool autoBow)
    {
        request(tier, autoBow);
        _display = _target;
    }

    void request(int tier, bool autoBow) { _target = {tier, tier > 0 && autoBow}; }
    Pose display() const { return _display; }
    bool pending() const { return _display.tier != _target.tier || _display.mounted != _target.mounted; }
    int promotion() const { return _target.tier > _display.tier ? _target.tier : 0; }
    bool recalling() const { return !_target.mounted; }

    bool deliver(float elapsed)
    {
        if (!pending() || elapsed < arrival) return false;
        _display = _target;
        return true;
    }

private:
    Pose _display;
    Pose _target;
};

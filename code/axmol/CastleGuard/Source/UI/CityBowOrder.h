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
        _present = false;
        request(tier, autoBow);
        _display = _target;
    }

    // 归来只覆盖城头的执弓者。指令没有改变，演出结束也不会自己传令。
    void welcome() { _present = true; }
    Pose display() const { return {_display.tier, !_present && _display.mounted}; }

    void request(int tier, bool autoBow)
    {
        _display = display();
        _present = false;
        _target = {tier, tier > 0 && autoBow};
    }

    void leaveTower(int tier, bool autoBow)
    {
        if (_present) request(tier, autoBow);
    }

    // 出征转场由武器系统直接交接，不再排一次钟楼传令。
    bool depart(int tier, bool autoBow)
    {
        if (!_present) return false;
        reset(tier, autoBow);
        return true;
    }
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
    bool _present = false;
    Pose _display;
    Pose _target;
};

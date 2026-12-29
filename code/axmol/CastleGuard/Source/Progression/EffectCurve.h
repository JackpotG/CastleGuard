#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

// Both the workshop and the tower extend their last authored value with the same numeric limits.
inline float extendEffect(double base,int steps,double rate,bool exponential)
{
    double value = base;
    if (!exponential)
        value += static_cast<double>(steps) * rate;
    else if (base != 0)
    {
        // 对数域计算避免大等级幂溢出；0 基数仍保持 0，倍率效果保持正数。
        const double exponent = std::log(std::abs(base)) + steps * std::log(rate);
        value = std::copysign(std::exp(std::clamp(exponent,
            std::log(static_cast<double>(std::numeric_limits<float>::min())),
            std::log(static_cast<double>(std::numeric_limits<float>::max())))), base);
    }
    return static_cast<float>(std::clamp(value, -static_cast<double>(std::numeric_limits<float>::max()),
        static_cast<double>(std::numeric_limits<float>::max())));
}

struct EffectTotal
{
    void apply(const std::string& operation,double value)
    {
        if(operation=="set") { _base=value; _set=true; }
        else if(operation=="add") _addition+=value;
        else if(operation=="multiply") _logMultiplier+=std::log(value);
    }
    double value(double base,double low,double high) const
    {
        const double result=((_set?_base:base)+_addition)*std::exp(std::clamp(_logMultiplier,-700.,700.));
        return std::clamp(result,low,high);
    }
private:
    bool _set=false;
    double _base=0,_addition=0,_logMultiplier=0;
};

#include "UI/ArrowTrail.h"

void ArrowTrail::launch(ax::Node* arrow, bool divine, int count, float interval)
{
    if (!_initialized)
    {
        _air.init(arrow, "oath-wind-0", -2);
        _feather.init(arrow, "oath-wind-0", -2);
        _glow.init(arrow, "oath-glow-ice", -1);
        _initialized = true;
    }
    _divine = divine;
    _weight = (.64f + .36f * bow_motion::ease(.09f, .45f, interval)) /
              std::sqrt(static_cast<float>(std::max(1, count)));
}

void ArrowTrail::advance(float age, float length)
{
    const auto wind = bow_motion::WindPose::sample(age, _divine);
    const auto prefix = _divine ? "oath-wind-" : "oath-breeze-";
    _air.frame(prefix, wind.headFrame);
    _air.show(0, 0, 1, 1, 0, wind.headAlpha * _weight);

    // 以弦槽为原点，羽根在前方 25 个单位。光放在羽片背后，保留金边和晶槽。
    const float alpha = wind.tailAlpha * _weight;
    _feather.frame(prefix, wind.tailFrame);
    _feather.show(0, length - 25, _divine ? .84f : 1.04f, .88f, 0, alpha);
    _glow.show(0, length - 12, .8f, .9f, 0, _divine ? .9f * alpha : 0.f);
}

void ArrowTrail::hide()
{
    _air.hide();
    _feather.hide();
    _glow.hide();
}

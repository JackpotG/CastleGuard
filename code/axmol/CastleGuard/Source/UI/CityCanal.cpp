#include "UI/CityCanal.h"
#include "UI/KingdomArt.h"

#include <algorithm>
#include <cmath>

using namespace ax;
namespace
{
constexpr int currents = 124, glints = 36;
constexpr float tau = 6.2831853f;

void streak(Sprite* sprite, float x, float y, float width, float height, float opacity)
{
    sprite->setPosition(x, -y);
    const auto size = sprite->getContentSize();
    sprite->setScale(width / size.width, height / size.height);
    sprite->setOpacity(static_cast<uint8_t>(opacity));
}
}

void CityCanal::init(Node* ground)
{
    for (int i = 0; i < currents; ++i)
    {
        auto* ripple = KingdomArt::place(ground, "canal-ripple");
        ripple->setColor(i % 4 == 0 ? Color3B(5,73,96) : i % 3 == 0 ? Color3B(252,255,208) : Color3B(159,255,244));
        _ripples.push_back(ripple);
    }
}

void CityCanal::initReflections(Node* sky)
{
    // 岸灯倒影与光源在同一层，避免被月色再压暗一次。
    for (int i = 0; i < glints; ++i)
    {
        auto* light = KingdomArt::place(sky, "canal-ripple", 0, 0, 2);
        light->setColor({255,222,126});
        _reflections.push_back(light);
    }
}

void CityCanal::addLily(Node* ground, std::string_view key, float x, float y)
{
    auto* wake = KingdomArt::place(ground, "canal-wake", x, -y);
    auto* pad = KingdomArt::place(ground, key, x, -y);
    _lilies.push_back({pad, wake, x, y});
}

CityCanal::Current CityCanal::current(int i, float seconds)
{
    // 每段水道的石沿各留半道长纹，靠近边缘时先淡出再折返到上游。
    const float depth = ((i * 47) % 127) / 126.f;
    const float speed = 9 + 17 * (1 - std::abs(2 * depth - 1)) + i % 5;
    const float u = std::fmod((i * 179 % 251) + seconds * speed, 251.f);
    const float phase = seconds * (2.2f + .11f * (i % 11)) + 2.4f * i;
    const float crest = .5f + .5f * std::sin(phase);
    const float fade = std::min({1.f, u / 14, (251-u) / 14});
    return {(i % 2 ? 455.f : 15.f) + u, 925 + depth * 44 + .65f * std::cos(phase),
            5 + i % 13 + crest * 9, (43 + 140 * crest) * fade};
}

void CityCanal::sample(float seconds, CityTime period, uint8_t prayer) const
{
    for (int i = 0; i < currents; ++i)
    {
        const auto flow = current(i, seconds);
        streak(_ripples[i], flow.x, flow.y, flow.width, i % 3 ? 2.1f : 2.9f, flow.opacity);
    }

    // 反光来自固定位置，只有短小的波峰在移动。祈愿时岸灯让位给汇向圣池的灯火。
    const bool night = period == CityTime::Night;
    const float ambient = period == CityTime::Day ? 0.f : (255 - prayer) / 255.f;
    for (int i = 0; i < glints; ++i)
    {
        auto* light = _reflections[i];
        light->setVisible(ambient > 0);
        if (ambient <= 0) continue;
        constexpr float lamps[]{96,236,488,628};
        const float phase = seconds * 3.3f + i * 2.7f;
        const float x = night ? lamps[i/9] + 5 * std::sin(i*i * 1.7f)
                              : (i % 2 ? 211 : 530) + 47 * std::sin(i*i * 1.2f);
        const float y = night ? 924 + i%9 * 3.5f : 925 + (i*13)%43;
        const float lightness = .5f + .5f * std::cos(phase);
        // 西岸第一盏灯下方有睡莲，反光止于叶片前。
        const float power = night ? (i >= 4 && i < 9 ? 0.f : 237.f - 17 * (i%9)) : 115.f;
        streak(light, x + 4 * std::sin(phase), y + .7f * std::sin(phase*.76f),
               6 + lightness * 16, 3.4f, ambient * power * (.42f + .58f * lightness));
    }
    for (const auto& lily : _lilies)
    {
        const float phase = seconds * 1.84f - lily.x * .072f;
        const float x = lily.x + std::sin(phase) * 2.3f;
        const float y = -lily.y + std::sin(phase * 1.65f) * .95f;
        lily.pad->setPosition(x,y);
        lily.pad->setRotation(6 * std::sin(phase - .5f));
        const float u = std::fmod(seconds / 2.1f + lily.x * .017f, 1.f);
        lily.wake->setPosition(x + 5 * u, y);
        lily.wake->setScale(.34f + .42f * u);
        lily.wake->setOpacity(static_cast<uint8_t>(192 * std::sin(u * tau * .5f)));
    }
}

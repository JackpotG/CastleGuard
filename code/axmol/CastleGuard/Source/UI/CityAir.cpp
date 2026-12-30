#include "UI/CityAir.h"
#include "UI/KingdomArt.h"

#include <cmath>

using namespace ax;

void CityAir::attach(Node* props, Sprite* sprite, std::string_view key, float scale, int order)
{
    const float x = sprite->getPositionX(), y = sprite->getPositionY();
    if (key.substr(0,3) == "oak")
    {
        _wind.tree(sprite);
        if (key.substr(0,4) == "oak2" || (scale > .72f && x < 660))
            _wind.leaf(props, x + 10 * scale, y + 73 * scale, scale, order);
    }
    else if (key.substr(0,5) == "hedge")
        _wind.shrub(sprite);
    else if (key.substr(0,6) == "banner")
        _wind.flag(props, x, y, .7f * scale, key == "banner1" ? 1 : -1, order);
    else if (key == "street-lamp")
        _lamps.push_back(KingdomArt::place(props, "lantern-glow", x, y + 42 * scale, order));
    else if (key.substr(0,8) == "cottage-" && scale >= .42f)
    {
        // 住宅烟囱在门轴外 27，屋面沿街倾斜。小摊没有炉灶。
        const float offset = key == "cottage-west" ? 18.f : -18.f;
        chimney(props, x + offset * scale, y + 139 * scale, scale, order);
    }
}

void CityAir::chimney(Node* props, float x, float y, float scale, int order)
{
    for (int i = 0; i < 6; ++i)
        _smoke.push_back({KingdomArt::place(props, "hearth-smoke", x, y, order),
                          {x,y}, scale, x * .017f + i / 6.f});
}

void CityAir::sample(float seconds, CityTime period, uint8_t prayer) const
{
    _wind.sample(seconds);
    const float ambient = (255 - prayer) / 255.f;
    for (const auto& puff : _smoke)
    {
        const float u = std::fmod(seconds / 3.6f + puff.phase, 1.f);
        const float bend = 24 * u * u + 5 * u * std::sin(seconds * 1.9f - 8 * u + .02f * puff.origin.x);
        puff.sprite->setPosition(puff.origin + Vec2(bend, 60 * u) * puff.scale);
        puff.sprite->setScale(puff.scale * (.23f + u * .66f));
        puff.sprite->setOpacity(static_cast<uint8_t>(142 * ambient * std::sin(3.14159f * u) * (1-u)));
    }
    const float lamp = period == CityTime::Night ? 1.f : period == CityTime::Day ? 0.f : .48f;
    for (auto* glow : _lamps)
    {
        const float p = glow->getPositionX() * .045f + glow->getPositionY() * .03f;
        const float pulse = 105 + 31 * std::sin(3 * seconds + p) + 15 * std::sin(7 * seconds - p);
        glow->setOpacity(static_cast<uint8_t>(pulse * lamp * ambient));
    }
}

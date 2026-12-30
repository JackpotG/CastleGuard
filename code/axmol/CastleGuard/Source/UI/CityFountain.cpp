#include "UI/CityFountain.h"
#include "UI/KingdomArt.h"

#include <cmath>
#include <string>

using namespace ax;

bool CityFountain::init()
{
    if (!Node::init()) return false;
    _light.sprite = Sprite::create();
    _water.sprite = Sprite::create();
    addChild(_light.sprite);
    addChild(_water.sprite, 1);
    return true;
}

int CityFountain::Cycle::frameAt(float elapsed) const
{
    const float phase = std::fmod(elapsed / seconds, 1.f);
    return static_cast<int>(phase * frames);
}

void CityFountain::Track::show(const Cycle& cycle, float elapsed, uint8_t opacity)
{
    sprite->setVisible(opacity > 0);
    if (!opacity) return;
    const int next = cycle.frameAt(elapsed);
    if (frame != next)
    {
        KingdomArt::frame(sprite, cycle.prefix + std::to_string(next));
        frame = next;
    }
    sprite->setOpacity(opacity);
}

void CityFountain::sample(float elapsed, CityTime period, uint8_t prayer)
{
    // 水流约一秒一轮，圣光则用近三秒升起。祈愿接手时随天色淡出，不重置相位。
    const int strength = period == CityTime::Night ? 155 : period == CityTime::Day ? 206 : 175;
    const int ambient = 255 - prayer;
    _water.show(water, elapsed, ambient * 208 / 255);
    _light.show(light, elapsed, ambient * strength / 255);
}

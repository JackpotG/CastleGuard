#pragma once

#include "UI/CityTime.h"
#include "UI/SceneryWind.h"

// 从街区原有落点挂接树冠、灯、炊烟和旗面。遮挡顺序由街区决定。
class CityAir
{
public:
    void attach(ax::Node* props, ax::Sprite* sprite, std::string_view key, float scale, int order);
    void chimney(ax::Node* props, float x, float y, float scale, int order);
    void sample(float seconds, CityTime period, uint8_t prayer) const;

private:
    struct Smoke
    {
        ax::Sprite* sprite;
        ax::Vec2 origin;
        float scale, phase;
    };
    SceneryWind _wind;
    std::vector<Smoke> _smoke;
    std::vector<ax::Sprite*> _lamps;
};

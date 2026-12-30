#pragma once

#include "UI/CityTime.h"
#include "axmol.h"

#include <string_view>
#include <vector>

// 水面在街区地面上、树木下。灯带位置与原稿中的河岸灯、斜照对应。
class CityCanal
{
public:
    void init(ax::Node* ground);
    void initReflections(ax::Node* sky);
    void addLily(ax::Node* ground, std::string_view key, float x, float y);
    void sample(float seconds, CityTime period, uint8_t prayer) const;

    struct Current
    {
        float x, y, width, opacity;
    };
    static Current current(int index, float seconds);

private:
    struct Lily
    {
        ax::Sprite* pad;
        ax::Sprite* wake;
        float x, y;
    };
    std::vector<Lily> _lilies;
    std::vector<ax::Sprite*> _ripples, _reflections;
};

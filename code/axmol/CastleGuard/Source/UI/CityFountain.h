#pragma once

#include "UI/CityTime.h"
#include "axmol.h"

// 喷泉底图由街区按脚底排序。水光在时段光图上方，随王城时钟取样。
class CityFountain final : public ax::Node
{
public:
    CREATE_FUNC(CityFountain);
    struct Cycle
    {
        const char* prefix;
        int frames;
        float seconds;
        int frameAt(float elapsed) const;
    };
    static constexpr Cycle water{"pool-water-", 24, 1.05f};
    static constexpr Cycle light{"pool-light-", 48, 2.8f};

    void sample(float elapsed, CityTime period, uint8_t prayer);

private:
    bool init() override;
    struct Track
    {
        ax::Sprite* sprite = nullptr;
        int frame = -1;
        void show(const Cycle& cycle, float elapsed, uint8_t opacity);
    };
    Track _water, _light;
};

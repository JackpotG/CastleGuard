#pragma once

#include "axmol.h"
#include "UI/CityAir.h"
#include "UI/CityStreetLife.h"
#include "UI/CityCanal.h"

#include <vector>

class CityBuildingView;
class CityFountain;

// 王城街区管理落点、遮挡和夜景图层。活动闸门、车队和面板由上层场景管理。
class KingdomDistrict final : public ax::Node
{
public:
    CREATE_FUNC(KingdomDistrict);
    CityBuildingView* workshop() const { return _workshop; }
    CityBuildingView* tower() const { return _tower; }
    CityBuildingView* archive() const { return _archive; }
    const std::vector<ax::Vec2>& windows() const { return _windows; }
    enum class Place { Home, Stall, Workshop, Tower, Archive };
    struct Door { ax::Vec2 threshold; Place place; };
    const std::vector<Door>& doors() const { return _doors; }
    void setPeriod(CityTime period);
    void advanceStreet(float dt, CityTime period, float greetingTime);
    void sampleEnvironment(float elapsed, CityTime period);
    ax::Color3B wallTint() const;
    uint8_t night() const { return _night->getOpacity(); }
    void setNight(uint8_t value);

private:
    bool init() override;
    std::vector<ax::Vec2> _windows;
    std::vector<Door> _doors;
    CityStreetLife _street;
    CityAir _air;
    CityCanal _canal;
    CityFountain* _fountain = nullptr;
    ax::Sprite *_night = nullptr, *_moon = nullptr, *_horizon = nullptr;
    uint8_t _sunlight = 255;
    ax::Color3B _stone = ax::Color3B::WHITE;
    CityBuildingView *_workshop = nullptr, *_tower = nullptr, *_archive = nullptr;
};

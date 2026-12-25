#pragma once

#include "axmol.h"

#include <vector>

class CityBuildingView;

// 王城街区管理落点、遮挡和夜景图层。活动闸门、车队和面板由上层场景管理。
class KingdomDistrict final : public ax::Node
{
public:
    CREATE_FUNC(KingdomDistrict);
    CityBuildingView* workshop() const { return _workshop; }
    CityBuildingView* tower() const { return _tower; }
    CityBuildingView* archive() const { return _archive; }
    const std::vector<ax::Vec2>& windows() const { return _windows; }
    uint8_t night() const { return _night->getOpacity(); }
    void setNight(uint8_t value) { _night->setOpacity(value); }

private:
    bool init() override;
    std::vector<ax::Vec2> _windows;
    ax::Sprite* _night = nullptr;
    CityBuildingView *_workshop = nullptr, *_tower = nullptr, *_archive = nullptr;
};

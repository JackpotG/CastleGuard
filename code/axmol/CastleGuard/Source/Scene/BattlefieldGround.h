#pragma once

#include "Scene/BattlefieldProps.h"
#include "UI/SceneryWind.h"
#include "axmol.h"

class IconView;

// 战场背景按地面、河岸、远雾、装饰的顺序摆放。
class BattlefieldGround : public ax::Node
{
public:
    static BattlefieldGround* create(bool illustrated = false);
    bool init() override;

    // 按战场矩形布局；moat 是熔岩带矩形（空矩形表示没有熔岩）。
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize, float wallTop, const ax::Rect& moat);
    void advance(float delta);
    // 只换熔岩带：与当前相同则什么都不做。必须先 layout 过。
    void setMoat(const ax::Rect& moat);

private:
    void layoutMoat();
    void initForest();

    SceneryWind _wind;
    float _elapsed = 0;

    ax::Sprite* _forest = nullptr;
    IconView* _terrain = nullptr;
    IconView* _haze = nullptr;
    ax::Sprite* _bank = nullptr;
    BattlefieldProps* _props = nullptr;
    ax::Vec2 _origin;
    ax::Size _visibleSize;
    float _wallTop = 0.0f;
    ax::Rect _moat = ax::Rect::ZERO;
    bool _laidOut = false;
};

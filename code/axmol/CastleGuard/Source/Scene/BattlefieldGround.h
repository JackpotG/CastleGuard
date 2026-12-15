#pragma once

#include "Scene/BattlefieldProps.h"
#include "Scene/MoatBankArt.h"
#include "axmol.h"

// 战场背景层：地面、远处的雾、地面装饰，以及有熔岩河时的河岸。
//
// 两个背景二选一：没有熔岩河用基础版（就是荒野的地形），有熔岩河用熔岩河衔接版（基础版加河岸）。
// 熔岩河不是盖在地面上的一条带，而是背景为它“留出河道”：河岸（焦土、冷却岩、岩浆裂口、暖光、河床）
// 和地面画在同一个 DrawNode 里，装饰避开河道、沿河岸补焦痕。
// 熔岩本身（LavaView）盖在河道上，与河岸共用同一条岸线，拼接处没有缝。
// 熔岩带变了（升级、展台预览）就按新的带重画；带没变则什么都不做。
class BattlefieldGround : public ax::Node
{
public:
    static BattlefieldGround* create();
    bool init() override;

    // 按战场矩形重画；moat 是熔岩带矩形（空矩形表示没有熔岩）。
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize, float wallTop, const ax::Rect& moat);
    // 只换熔岩带：与当前相同则什么都不做。必须先 layout 过。
    void setMoat(const ax::Rect& moat);

private:
    void rebuild();

    ax::DrawNode* _art = nullptr;
    BattlefieldProps* _props = nullptr;
    ax::Vec2 _origin;
    ax::Size _visibleSize;
    float _wallTop = 0.0f;
    ax::Rect _moat = ax::Rect::ZERO;
    bool _laidOut = false;
};

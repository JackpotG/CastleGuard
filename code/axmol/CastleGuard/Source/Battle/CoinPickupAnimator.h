#pragma once

#include "axmol.h"

#include <vector>

class IconView;
class NumberView;

// 只负责击杀金币从怪物位置飞入钱箱的表现；实际奖励由 GameData 入账。
class CoinPickupAnimator
{
public:
    void init(ax::Node* parent);
    void spawn(const ax::Vec2& position, int amount);
    bool update(float delta, const ax::Vec2& target);
    bool clear();
    int pendingAmount() const { return _pendingAmount; }

private:
    struct Pickup
    {
        enum class Phase { Idle, Popup, Flying };
        ax::Node* popup = nullptr;
        NumberView* popupAmount = nullptr;
        IconView* coin = nullptr;
        ax::Vec2 start;
        ax::Vec2 flightStart;
        float elapsed = 0.0f;
        int amount = 0;
        Phase phase = Phase::Idle;
    };

    std::vector<Pickup> _pool;
    int _pendingAmount = 0;
};

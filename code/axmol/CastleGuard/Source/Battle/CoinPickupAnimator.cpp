#include "Battle/CoinPickupAnimator.h"

#include <algorithm>

using namespace ax;

namespace
{
constexpr int POOL_SIZE = 64;
constexpr float POPUP_TIME = 0.38f;
constexpr float FLIGHT_TIME = 0.72f;
}

void CoinPickupAnimator::init(Node* parent)
{
    _pool.reserve(POOL_SIZE);
    for (int i = 0; i < POOL_SIZE; ++i)
    {
        Pickup pickup;
        pickup.popup = Node::create();
        auto popupIcon = DrawNode::create();
        popupIcon->drawSolidCircle(Vec2(-14.0f, 0.0f), 8.0f, 0.0f, 16,
                                   Color4F(0.95f, 0.65f, 0.12f, 1.0f));
        popupIcon->drawCircle(Vec2(-14.0f, 0.0f), 6.0f, 0.0f, 16, false,
                              Color4F(1.0f, 0.88f, 0.35f, 1.0f), 1.5f);
        pickup.popup->addChild(popupIcon);
        pickup.popupAmount = Label::createWithSystemFont("", "Arial", 22);
        pickup.popupAmount->setAnchorPoint(Vec2(0.0f, 0.5f));
        pickup.popupAmount->setPosition(Vec2::ZERO);
        pickup.popupAmount->setTextColor(Color4B(255, 222, 105, 255));
        pickup.popupAmount->enableOutline(Color4B(36, 25, 13, 230), 2);
        pickup.popup->addChild(pickup.popupAmount);
        pickup.popup->setVisible(false);
        parent->addChild(pickup.popup, 5);

        pickup.coin = DrawNode::create();
        pickup.coin->drawSolidCircle(Vec2::ZERO, 7.0f, 0.0f, 16,
                                    Color4F(0.95f, 0.65f, 0.12f, 1.0f));
        pickup.coin->drawCircle(Vec2::ZERO, 5.0f, 0.0f, 16, false,
                                Color4F(1.0f, 0.88f, 0.35f, 1.0f), 1.5f);
        pickup.coin->setVisible(false);
        parent->addChild(pickup.coin, 5);
        _pool.push_back(pickup);
    }
}

void CoinPickupAnimator::spawn(const Vec2& position, int amount)
{
    for (auto& pickup : _pool)
    {
        if (pickup.phase != Pickup::Phase::Idle)
            continue;
        pickup.start = position;
        pickup.flightStart = position + Vec2(0.0f, 32.0f);
        pickup.elapsed = 0.0f;
        pickup.amount = amount;
        pickup.phase = Pickup::Phase::Popup;
        pickup.popupAmount->setString(StringUtils::format("+%d", amount));
        pickup.popup->setPosition(position);
        pickup.popup->setOpacity(255);
        pickup.popup->setScale(0.85f);
        pickup.popup->setVisible(true);
        pickup.coin->setVisible(false);
        _pendingAmount += amount;
        return;
    }
    // 池满时奖励已入账，钱箱直接显示这笔金币。
}

bool CoinPickupAnimator::update(float delta, const Vec2& target)
{
    bool arrived = false;
    for (auto& pickup : _pool)
    {
        if (pickup.phase == Pickup::Phase::Idle)
            continue;
        pickup.elapsed += delta;
        if (pickup.phase == Pickup::Phase::Popup)
        {
            const float t = std::min(1.0f, pickup.elapsed / POPUP_TIME);
            const float ease = 1.0f - (1.0f - t) * (1.0f - t);
            pickup.popup->setPosition(pickup.start + Vec2(0.0f, 32.0f * ease));
            pickup.popup->setScale(0.85f + 0.15f * ease);
            if (t >= 1.0f)
            {
                pickup.popup->setVisible(false);
                pickup.coin->setPosition(pickup.flightStart);
                pickup.coin->setScale(1.0f);
                pickup.coin->setVisible(true);
                pickup.elapsed = 0.0f;
                pickup.phase = Pickup::Phase::Flying;
            }
            continue;
        }
        const float t = std::min(1.0f, pickup.elapsed / FLIGHT_TIME);
        const Vec2 control((pickup.flightStart.x + target.x) * 0.5f,
                           std::max(pickup.flightStart.y, target.y) + 70.0f);
        const float remaining = 1.0f - t;
        pickup.coin->setPosition(pickup.flightStart * (remaining * remaining) +
                                 control * (2.0f * remaining * t) + target * (t * t));
        pickup.coin->setScale(1.0f - t * 0.35f);
        if (t >= 1.0f)
        {
            pickup.coin->setVisible(false);
            pickup.phase = Pickup::Phase::Idle;
            _pendingAmount -= pickup.amount;
            pickup.amount = 0;
            arrived = true;
        }
    }
    return arrived;
}

bool CoinPickupAnimator::clear()
{
    const bool hadPending = _pendingAmount > 0;
    for (auto& pickup : _pool)
    {
        pickup.phase = Pickup::Phase::Idle;
        pickup.amount = 0;
        pickup.popup->setVisible(false);
        pickup.coin->setVisible(false);
    }
    _pendingAmount = 0;
    return hadPending;
}

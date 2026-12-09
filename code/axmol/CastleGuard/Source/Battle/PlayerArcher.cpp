#include "Battle/PlayerArcher.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

using namespace ax;

PlayerArcher::Tuning PlayerArcher::_tuning;

namespace
{
constexpr int MAX_MULTI_SHOT_COUNT = 8;
constexpr int ARROW_POOL_SIZE = 256;
constexpr float RAD2DEG = 57.2957795f;
constexpr float MULTI_SHOT_SPREAD = 0.10f;
constexpr float ARROW_SPAWN_FORWARD_OFFSET = 24.0f;
constexpr float BOW_MULTI_ARROW_SPACING = 6.0f;
constexpr float ARROW_VISUAL_SCALE = 1.25f;
constexpr float OUT_OF_BOUNDS_MARGIN = 80.0f;
}

Node* PlayerArcher::createBow(float rotation, Node*& visual, Node*& arrowMount)
{
    auto* weapon = Node::create();
    visual = Node::create();
    arrowMount = Node::create();
    auto* bow = DrawNode::create();
    const Color4F outline(0.16f, 0.09f, 0.04f, 1.0f);
    const Color4F wood(0.72f, 0.40f, 0.14f, 1.0f);
    const Color4F highlight(0.94f, 0.68f, 0.26f, 1.0f);
    const Color4F stringColor(0.88f, 0.90f, 0.86f, 0.95f);
    const Vec2 leftTip(-36.0f, 13.0f);
    const Vec2 leftMid(-23.0f, 23.0f);
    const Vec2 center(0.0f, 29.0f);
    const Vec2 rightMid(23.0f, 23.0f);
    const Vec2 rightTip(36.0f, 13.0f);

    bow->drawLine(leftTip, leftMid, outline, 9.0f);
    bow->drawLine(leftMid, center, outline, 9.0f);
    bow->drawLine(center, rightMid, outline, 9.0f);
    bow->drawLine(rightMid, rightTip, outline, 9.0f);
    bow->drawLine(leftTip, leftMid, wood, 5.0f);
    bow->drawLine(leftMid, center, highlight, 5.0f);
    bow->drawLine(center, rightMid, highlight, 5.0f);
    bow->drawLine(rightMid, rightTip, wood, 5.0f);
    bow->drawLine(leftTip, rightTip, stringColor, 2.0f);
    bow->drawSolidRect(Vec2(-5.0f, 23.0f), Vec2(5.0f, 35.0f),
                       Color4F(0.24f, 0.14f, 0.07f, 1.0f));

    visual->addChild(bow);
    weapon->addChild(visual);
    weapon->addChild(arrowMount, 1);
    weapon->setRotation(rotation);
    return weapon;
}

void PlayerArcher::init(Node* battleRoot)
{
    _battleRoot = battleRoot;
    _arrows.reserve(ARROW_POOL_SIZE);
    for (int i = 0; i < ARROW_POOL_SIZE; ++i)
    {
        Arrow arrow;
        arrow.node = DrawNode::create();
        arrow.node->drawSolidRect(Vec2(-12, -1.5f), Vec2(8, 1.5f), Color4F(0.85f, 0.72f, 0.40f, 1.0f));
        arrow.node->drawSolidTriangle(Vec2(8, 4.5f), Vec2(8, -4.5f), Vec2(18, 0),
                                     Color4F(0.92f, 0.90f, 0.85f, 1.0f),
                                     Color4F(0.92f, 0.90f, 0.85f, 1.0f));
        arrow.node->setVisible(false);
        _battleRoot->addChild(arrow.node, 3);
        _arrows.push_back(arrow);
    }
}

void PlayerArcher::reparent(Arrow& arrow, Node* parent, int localZOrder)
{
    if (!arrow.node || !parent)
        return;
    if (arrow.node->getParent() == parent)
    {
        arrow.node->setLocalZOrder(localZOrder);
        return;
    }
    // A temporary retain keeps the pooled node alive while changing its parent.
    arrow.node->retain();
    arrow.node->removeFromParentAndCleanup(false);
    parent->addChild(arrow.node, localZOrder);
    arrow.node->release();
}

void PlayerArcher::park(Arrow& arrow)
{
    if (!arrow.node)
        return;
    reparent(arrow, _battleRoot, 3);
    arrow.active = false;
    arrow.loaded = false;
    arrow.loadedShotIndex = -1;
    arrow.node->setScale(1.0f);
    arrow.node->setVisible(false);
}

void PlayerArcher::clear()
{
    for (auto& arrow : _arrows)
        park(arrow);
}

void PlayerArcher::placeBow(Node* parent, const Vec2& position, float rotation, float scale, int zOrder)
{
    clear();
    removeBow();
    _bow = createBow(rotation, _bowVisual, _arrowMount);
    _position = position;
    _bow->setPosition(position);
    _bow->setScale(scale);
    parent->addChild(_bow, zOrder);
}

void PlayerArcher::removeBow()
{
    if (_bow)
        _bow->removeFromParent();
    _bow = nullptr;
    _bowVisual = nullptr;
    _arrowMount = nullptr;
}

void PlayerArcher::resetCooldown()
{
    _fireCooldown = 0.0f;
}

void PlayerArcher::resetAim()
{
    if (_bow)
        _bow->setRotation(0.0f);
}

void PlayerArcher::advanceCooldown(float delta, bool bypassCooldown)
{
    _fireCooldown = bypassCooldown ? 0.0f : std::max(0.0f, _fireCooldown - delta);
}

void PlayerArcher::refreshLoaded(const PlayerCombatStats& stats)
{
    if (!_arrowMount || _fireCooldown > 0.0f)
        return;

    const int count = std::clamp(stats.multiShotCount, 1, MAX_MULTI_SHOT_COUNT);
    int loadedCount = 0;
    for (const auto& arrow : _arrows)
        loadedCount += arrow.loaded ? 1 : 0;
    if (loadedCount == count)
    {
        _arrowMount->setVisible(true);
        for (auto& arrow : _arrows)
            if (arrow.loaded)
                arrow.node->setVisible(true);
        return;
    }

    _arrowMount->setVisible(false);
    for (auto& arrow : _arrows)
        if (arrow.loaded)
            park(arrow);

    std::array<Arrow*, MAX_MULTI_SHOT_COUNT> reserved{};
    int reservedCount = 0;
    for (auto& arrow : _arrows)
    {
        if (!arrow.active && !arrow.loaded)
        {
            reserved[reservedCount++] = &arrow;
            if (reservedCount == count)
                break;
        }
    }
    if (reservedCount != count)
        return;

    const float bowScale = _bow ? _bow->getScaleX() : 1.0f;
    for (int shot = 0; shot < count; ++shot)
    {
        auto& arrow = *reserved[shot];
        const float centeredShot = shot - (count - 1) * 0.5f;
        const float offset = centeredShot * MULTI_SHOT_SPREAD;
        const Vec2 localDirection(-sinf(offset), cosf(offset));
        reparent(arrow, _arrowMount, shot);
        arrow.active = false;
        arrow.loaded = true;
        arrow.loadedShotIndex = shot;
        arrow.node->setPosition(localDirection * ARROW_SPAWN_FORWARD_OFFSET +
                                Vec2(-centeredShot * BOW_MULTI_ARROW_SPACING, 0.0f));
        arrow.node->setRotation(-90.0f - offset * RAD2DEG);
        arrow.node->setScale(bowScale > 0.0f ? ARROW_VISUAL_SCALE / bowScale : ARROW_VISUAL_SCALE);
        arrow.node->setVisible(true);
    }
    _arrowMount->setVisible(true);
}

void PlayerArcher::aimAt(const Vec2& target)
{
    if (!_bow)
        return;
    const Vec2 direction = target - _position;
    if (direction.lengthSquared() < 1.0f)
        return;
    _bow->setRotation(90.0f - atan2f(direction.y, direction.x) * RAD2DEG);
}

void PlayerArcher::animateFire()
{
    if (!_bowVisual)
        return;
    _bowVisual->stopAllActions();
    _bowVisual->setScale(1.14f, 0.82f);
    _bowVisual->runAction(Sequence::create(ScaleTo::create(0.055f, 0.94f, 1.10f),
                                            ScaleTo::create(0.105f, 1.0f, 1.0f), nullptr));
}

void PlayerArcher::fireAt(const Vec2& target, const PlayerCombatStats& stats)
{
    Vec2 dir = target - _position;
    if (dir.lengthSquared() < 1.0f)
        return;
    aimAt(target);
    if (_fireCooldown > 0.0f)
        return;
    dir.normalize();

    const int count = std::clamp(stats.multiShotCount, 1, MAX_MULTI_SHOT_COUNT);
    const float baseAngle = atan2f(dir.y, dir.x);
    refreshLoaded(stats);
    std::array<Arrow*, MAX_MULTI_SHOT_COUNT> volley{};
    for (auto& arrow : _arrows)
        if (arrow.loaded && arrow.loadedShotIndex >= 0 && arrow.loadedShotIndex < count)
            volley[arrow.loadedShotIndex] = &arrow;
    for (int shot = 0; shot < count; ++shot)
        if (!volley[shot])
        {
            AXLOGD("[ContinuousFire] waiting for full volley: required={}, poolCapacity={}",
                   count, ARROW_POOL_SIZE);
            return;
        }

    for (int shot = 0; shot < count; ++shot)
    {
        Arrow& arrow = *volley[shot];
        const float centeredShot = shot - (count - 1) * 0.5f;
        const float angle = baseAngle + centeredShot * MULTI_SHOT_SPREAD;
        const Vec2 shotDir(cosf(angle), sinf(angle));
        const Vec2 worldPosition = arrow.node->convertToWorldSpace(Vec2::ZERO);
        reparent(arrow, _battleRoot, 3);
        arrow.node->setPosition(_battleRoot->convertToNodeSpace(worldPosition));
        const bool critical = static_cast<float>(rand()) / static_cast<float>(RAND_MAX) < stats.criticalChance;
        arrow.active = true;
        arrow.loaded = false;
        arrow.loadedShotIndex = -1;
        arrow.damage = critical ? static_cast<int>(std::ceil(stats.arrowDamage * stats.multiShotDamage * stats.criticalDamage))
                                : static_cast<int>(std::ceil(stats.arrowDamage * stats.multiShotDamage));
        arrow.knockbackDistance = stats.knockbackDistance;
        arrow.poisonSlow = stats.poisonSlow;
        arrow.poisonDuration = stats.poisonDuration;
        arrow.velocity = shotDir * _tuning.arrowSpeed;
        arrow.node->setRotation(-angle * RAD2DEG);
        arrow.node->setScale(critical ? ARROW_VISUAL_SCALE * 1.35f : ARROW_VISUAL_SCALE);
        arrow.node->setVisible(true);
    }
    animateFire();
    _fireCooldown = stats.fireInterval;
}

void PlayerArcher::updateProjectiles(float delta, const Rect& bounds,
                                      const std::function<bool(const ArrowHit&)>& hitTest)
{
    for (auto& arrow : _arrows)
    {
        if (!arrow.active)
            continue;
        if (_tuning.arrowGravity != 0.0f)
        {
            arrow.velocity.y -= _tuning.arrowGravity * delta;
            arrow.node->setRotation(-atan2f(arrow.velocity.y, arrow.velocity.x) * RAD2DEG);
        }
        const Vec2 pos = arrow.node->getPosition() + arrow.velocity * delta;
        arrow.node->setPosition(pos);
        const bool outside = pos.x < bounds.getMinX() - OUT_OF_BOUNDS_MARGIN ||
                             pos.x > bounds.getMaxX() + OUT_OF_BOUNDS_MARGIN ||
                             pos.y < bounds.getMinY() - OUT_OF_BOUNDS_MARGIN ||
                             pos.y > bounds.getMaxY() + OUT_OF_BOUNDS_MARGIN;
        if (hitTest({pos, arrow.damage, arrow.knockbackDistance, arrow.poisonSlow, arrow.poisonDuration}) || outside)
        {
            arrow.active = false;
            arrow.node->setVisible(false);
        }
    }
}

#include "Battle/PlayerArcher.h"

#include "Battle/BattleFrames.h"
#include "Battle/BowPose.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

using namespace ax;

PlayerArcher::Tuning PlayerArcher::_tuning;

namespace
{
constexpr int MAX_MULTI_SHOT_COUNT = ArrowVolley::CAPACITY;
constexpr int ARROW_POOL_SIZE = 256;
constexpr float RAD2DEG = 57.2957795f;
constexpr float ARROW_VISUAL_SCALE = 1.25f;
constexpr float OUT_OF_BOUNDS_MARGIN = 80.0f;
}

Node* PlayerArcher::createBow(float rotation, Node*& visual, Node*& arrowMount)
{
    auto* weapon = Node::create();
    visual = Node::create();
    arrowMount = Node::create();
    arrowMount->setCascadeOpacityEnabled(true);
    // 弓身是图集精灵；开火动画（animateFire）缩放的是 visual 节点，与显示方式无关
    auto* bow = IconView::create();
    bow->show(BattleFrames::BOW);

    visual->addChild(bow);
    weapon->addChild(visual);
    weapon->addChild(arrowMount, 1);
    weapon->setRotation(rotation);
    return weapon;
}

void PlayerArcher::init(Node* projectiles)
{
    _flight = projectiles;
    _arrows.reserve(ARROW_POOL_SIZE);
    for (int i = 0; i < ARROW_POOL_SIZE; ++i)
    {
        Arrow arrow;
        arrow.node = Node::create();
        arrow.node->setCascadeOpacityEnabled(true);
        arrow.node->setVisible(false);
        _flight->addChild(arrow.node, 0);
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
    reparent(arrow, _flight, 0);
    arrow.active = false;
    arrow.loaded = false;
    arrow.loadedShotIndex = -1;
    arrow.node->setScale(1.0f);
    arrow.visual.hide();
    arrow.node->setVisible(false);
}

void PlayerArcher::clear()
{
    _lastShot = nullptr;
    for (auto& arrow : _arrows)
        park(arrow);
}

void PlayerArcher::placeBow(Node* parent, const Vec2& position, float rotation, float scale, int zOrder)
{
    clear();
    removeBow();
    _bow = createBow(rotation, _bowVisual, _arrowMount);
    setSacred(_sacred);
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
    _fireCooldown = _reloadDuration = 0.0f;
}

void PlayerArcher::setSacred(bool sacred)
{
    if (_bowVisual) _bowVisual->setVisible(!sacred);
    if (_sacred == sacred) return;
    _sacred = sacred;
    for (auto& arrow : _arrows)
        if (arrow.loaded) decorate(arrow);
}

void PlayerArcher::decorate(Arrow& arrow)
{
    if (_sacred) arrow.visual.attach(arrow.node);
    else arrow.visual.hide();
    if (!_sacred && !arrow.plain)
    {
        arrow.plain = IconView::create();
        arrow.plain->show(BattleFrames::ARROW);
        arrow.node->addChild(arrow.plain);
    }
    if (arrow.plain) arrow.plain->setVisible(!_sacred);
}

void PlayerArcher::present(const bow_motion::Pose& pose)
{
    _poseTime = pose.time;
    _handoff = pose.p;
    if (!_sacred || !_arrowMount) return;
    _arrowMount->setOpacity(static_cast<uint8_t>(255 * pose.load));
    if (pose.load <= 0) return;
    int count = 0;
    for (const auto& arrow : _arrows) if (arrow.loaded) ++count;
    for (auto& arrow : _arrows)
        if (arrow.loaded) arrow.visual.nock(pose, count);
}

BowPose PlayerArcher::reloadPose() const
{
    const bool leaving = _lastShot && _lastShot->active && _lastShot->relicShot;
    return BowPose::sample(_fireCooldown, _reloadDuration, leaving ? _lastShot->visual.flightAge() : 0.f);
}

std::optional<float> PlayerArcher::departingNock() const
{
    if (!_lastShot || !_lastShot->active || !_lastShot->relicShot) return std::nullopt;
    return _lastShot->visual.departingNock();
}

void PlayerArcher::settleAim(float dt)
{
    // 随回城镜头收回瞄准，保持箭和弓身共用同一个旋转中心。
    const float angle = std::remainder(rotation(), 360.f);
    if (angle == 0.f) return;
    const float next = angle * std::exp(-8.f * dt);
    _bow->setRotation(std::abs(next) < .05f ? 0.f : next);
}

void PlayerArcher::advanceCooldown(float delta, bool bypassCooldown)
{
    _fireCooldown = bypassCooldown ? 0.0f : std::max(0.0f, _fireCooldown - delta);
}

void PlayerArcher::refreshLoaded(const PlayerCombatStats& stats)
{
    if (!_arrowMount || (!_sacred && _fireCooldown > 0)) return;
    const auto pose = reloadPose();
    if (pose.arrow <= 0) return;
    _arrowMount->setOpacity(static_cast<uint8_t>(255*pose.arrow));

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

    const auto drawing = bow_motion::Pose::sample(_poseTime, _handoff, pose);
    const float bowScale = _bow ? _bow->getScaleX() : 1.0f;
    for (int shot = 0; shot < count; ++shot)
    {
        auto& arrow = *reserved[shot];
        const float offset = ArrowAim::spread(shot, count);
        reparent(arrow, _arrowMount, shot);
        arrow.active = false;
        arrow.loaded = true;
        decorate(arrow);
        if (_sacred) arrow.visual.nock(drawing, count);
        arrow.loadedShotIndex = shot;
        arrow.node->setPosition(ArrowAim::loadedPosition(shot, count));
        arrow.node->setRotation(-90.0f - offset * RAD2DEG);
        arrow.node->setScale(_sacred ? 1.f : ARROW_VISUAL_SCALE / std::max(.01f, bowScale));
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
    if (_sacred || !_bowVisual)
        return;
    _bowVisual->stopAllActions();
    _bowVisual->setScale(1.14f, 0.82f);
    _bowVisual->runAction(Sequence::create(ScaleTo::create(0.055f, 0.94f, 1.10f),
                                            ScaleTo::create(0.105f, 1.0f, 1.0f), nullptr));
}

ArrowVolley PlayerArcher::plan(const ArrowAim& aim, const Vec2& touch, const PlayerCombatStats& stats) const
{
    const float speed = _tuning.arrowSpeed * stats.arrowSpeedScale;
    const bool straight = _tuning.arrowGravity == 0 && speed > 0;
    return aim.plan(_position, _bow ? _bow->getScaleX() : 1, touch, stats.multiShotCount, speed,
                    straight && _tuning.assist, straight && _tuning.guide);
}

bool PlayerArcher::fire(const ArrowVolley& plan, const PlayerCombatStats& stats, bool divine)
{
    const int count = plan.count;
    if (count == 0 || !_bow) return false;
    aimAt(plan.aim);
    if (_fireCooldown > 0.0f) return false;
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
            return false;
        }

    _lastShot = volley[count / 2];
    const auto release = bow_motion::Pose::sample(_poseTime, _handoff, {});
    for (int shot = 0; shot < count; ++shot)
    {
        Arrow& arrow = *volley[shot];
        const auto& path = plan.arrows[shot];
        reparent(arrow, _flight, 0);
        arrow.node->setPosition(path.origin);
        const bool critical = static_cast<float>(rand()) / static_cast<float>(RAND_MAX) < stats.criticalChance;
        arrow.active = true;
        arrow.source = divine ? CombatSource::Player : CombatSource::Machine;
        arrow.relicShot = _sacred;
        arrow.loaded = false;
        decorate(arrow);
        arrow.loadedShotIndex = -1;
        arrow.critical = critical;
        arrow.damage = critical ? static_cast<int>(std::ceil(stats.arrowDamage * stats.multiShotDamage * stats.criticalDamage))
                                : static_cast<int>(std::ceil(stats.arrowDamage * stats.multiShotDamage));
        arrow.knockbackDistance = stats.knockbackDistance;
        arrow.poisonSlow = stats.poisonSlow;
        arrow.poisonDuration = stats.poisonDuration;
        arrow.velocity = path.direction * plan.speed;
        arrow.node->setRotation(-atan2f(path.direction.y, path.direction.x) * RAD2DEG);
        arrow.node->setScale(_sacred ? scale() : ARROW_VISUAL_SCALE * (critical ? 1.22f : 1.f));
        if (_sacred)
        {
            arrow.visual.nock(release, count);
            arrow.visual.launch(divine, count, stats.fireInterval, critical);
        }
        arrow.node->setVisible(true);
    }
    animateFire();
    _fireCooldown = _reloadDuration = stats.fireInterval;
    return true;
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
        const Vec2 previous = arrow.node->getPosition();
        const Vec2 pos = previous + arrow.velocity * delta;
        arrow.node->setPosition(pos);
        if (arrow.relicShot) arrow.visual.travel(delta, (pos - previous).length() / std::max(.01f, arrow.node->getScaleX()));
        const bool outside = pos.x < bounds.getMinX() - OUT_OF_BOUNDS_MARGIN ||
                             pos.x > bounds.getMaxX() + OUT_OF_BOUNDS_MARGIN ||
                             pos.y < bounds.getMinY() - OUT_OF_BOUNDS_MARGIN ||
                             pos.y > bounds.getMaxY() + OUT_OF_BOUNDS_MARGIN;
        if (hitTest({previous, pos, arrow.damage, arrow.knockbackDistance, arrow.poisonSlow,
                     arrow.poisonDuration, arrow.source, arrow.critical}) || outside)
        {
            arrow.active = false;
            arrow.visual.hide();
            arrow.node->setVisible(false);
        }
    }
}

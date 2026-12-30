#pragma once

#include "Battle/CombatDamage.h"
#include "Battle/RunBuff.h"
#include "Battle/ArrowAim.h"
#include "UI/OathArrow.h"
#include "UI/IconView.h"
#include "axmol.h"

#include <functional>
#include <vector>

// Owns the bow, its loaded arrows, and every arrow in flight.
class PlayerArcher
{
public:
    struct Tuning
    {
        float arrowSpeed = 900.0f;
        bool assist = true;
        bool guide = true;
        float arrowGravity = 0.0f;
        float fastFireInterval = 0.18f;
        float campaignFireInterval = 1.0f;
    };

    struct ArrowHit
    {
        ax::Vec2 previous, position;
        int damage;
        float knockbackDistance;
        float poisonSlow = 0, poisonDuration = 0;
        CombatSource source = CombatSource::Player;
        bool critical = false;
    };

    void init(ax::Node* projectiles);
    void placeBow(ax::Node* parent, const ax::Vec2& position, float rotation, float scale, int zOrder);
    void removeBow();
    void clear();
    void resetCooldown();
    void settleAim(float dt);
    void setSacred(bool sacred);
    void advanceCooldown(float delta, bool bypassCooldown);
    void refreshLoaded(const PlayerCombatStats& stats);
    void aimAt(const ax::Vec2& target);
    ArrowVolley plan(const ArrowAim& aim, const ax::Vec2& touch, const PlayerCombatStats& stats) const;
    bool fire(const ArrowVolley& shot, const PlayerCombatStats& stats, bool divine);
    void present(const bow_motion::Pose& pose);
    BowPose reloadPose() const;
    std::optional<float> departingNock() const;
    float rotation() const { return _bow ? _bow->getRotation() : 0.f; }
    float heading() const { return (90.f - rotation()) * .01745329252f; }
    float scale() const { return _bow ? _bow->getScaleX() : 1.f; }
    float reloadRemaining() const { return _fireCooldown; }
    float reloadDuration() const { return _reloadDuration; }
    void updateProjectiles(float delta, const ax::Rect& visibleBounds,
                           const std::function<bool(const ArrowHit&)>& hitTest);

    const ax::Vec2& position() const { return _position; }
    const Tuning& tuning() const { return _tuning; }
    Tuning& tuning() { return _tuning; }

private:
    struct Arrow
    {
        ax::Node* node = nullptr;  // 原点在箭尖
        OathArrow visual;
        IconView* plain = nullptr;
        ax::Vec2 velocity;
        int damage = 1;
        float knockbackDistance = 0.0f;
        float poisonSlow = 0, poisonDuration = 0;
        CombatSource source = CombatSource::Player;
        bool critical = false;
        int loadedShotIndex = -1;
        bool loaded = false;
        bool active = false;
        bool relicShot = false;
    };

    static ax::Node* createBow(float rotation, ax::Node*& visual, ax::Node*& arrowMount);
    void reparent(Arrow& arrow, ax::Node* parent, int localZOrder);
    void park(Arrow& arrow);
    void decorate(Arrow& arrow);
    void animateFire();

    ax::Node* _flight = nullptr;
    ax::Node* _bow = nullptr;
    ax::Node* _bowVisual = nullptr;
    bool _sacred = false;
    ax::Node* _arrowMount = nullptr;
    ax::Vec2 _position = ax::Vec2::ZERO;
    std::vector<Arrow> _arrows;
    Arrow* _lastShot = nullptr;  // 指向固定池，齐射只取中间一支约束弦心。
    float _poseTime = 0, _handoff = 1;
    float _fireCooldown = 0.0f;
    float _reloadDuration = 0.0f;
    static Tuning _tuning;
};

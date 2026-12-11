#pragma once

#include "Battle/RunBuff.h"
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
        float arrowSpeed = 1000.0f;
        float arrowGravity = 0.0f;
        float fastFireInterval = 0.18f;
        float campaignFireInterval = 1.0f;
    };

    struct ArrowHit
    {
        ax::Vec2 position;
        int damage;
        float knockbackDistance;
        float poisonSlow = 0, poisonDuration = 0;
    };

    void init(ax::Node* battleRoot);
    void placeBow(ax::Node* parent, const ax::Vec2& position, float rotation, float scale, int zOrder);
    void removeBow();
    void clear();
    void resetCooldown();
    void resetAim();
    void advanceCooldown(float delta, bool bypassCooldown);
    void refreshLoaded(const PlayerCombatStats& stats);
    void aimAt(const ax::Vec2& target);
    void fireAt(const ax::Vec2& target, const PlayerCombatStats& stats);
    void updateProjectiles(float delta, const ax::Rect& visibleBounds,
                           const std::function<bool(const ArrowHit&)>& hitTest);

    const ax::Vec2& position() const { return _position; }
    const Tuning& tuning() const { return _tuning; }
    Tuning& tuning() { return _tuning; }

private:
    struct Arrow
    {
        IconView* node = nullptr;  // 图集精灵，帧见 BattleFrames::ARROW
        ax::Vec2 velocity;
        int damage = 1;
        float knockbackDistance = 0.0f;
        float poisonSlow = 0, poisonDuration = 0;
        int loadedShotIndex = -1;
        bool loaded = false;
        bool active = false;
    };

    static ax::Node* createBow(float rotation, ax::Node*& visual, ax::Node*& arrowMount);
    void reparent(Arrow& arrow, ax::Node* parent, int localZOrder);
    void park(Arrow& arrow);
    void animateFire();

    ax::Node* _battleRoot = nullptr;
    ax::Node* _bow = nullptr;
    ax::Node* _bowVisual = nullptr;
    ax::Node* _arrowMount = nullptr;
    ax::Vec2 _position = ax::Vec2::ZERO;
    std::vector<Arrow> _arrows;
    float _fireCooldown = 0.0f;
    static Tuning _tuning;
};

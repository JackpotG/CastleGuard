#pragma once

#include "UI/EffectLayers.h"
#include "UI/SpellMotion.h"
#include <optional>

class SpellView
{
public:
    void init(ax::Node* battle, ax::Node* projectiles);
    void layout(const ax::Rect& field);
    void aim(ResearchSpellId id, const SpellLevel& level, ax::Vec2 point, uint32_t castId);
    void cancelAim();
    void impact(const SpellBurst& burst);
    void contact(SpellElement element, ax::Vec2 point, float radius);
    void status(const ResearchEnemyStatus& state, ax::Vec2 center, float radius, float phase);
    void advance(float dt, const ResearchSpellCasts& casts, ax::Vec2 origin);
    void clear();

private:
    struct Impact { SpellBurst burst; float age; };
    struct Hit { ax::Vec2 point; float size, age; SpellElement element; };
    void paint(const SpellMotion::Pose& pose, bool aiming = false);
    void drawAim();
    uint32_t drawSky(const ResearchSpellCasts& casts);

    EffectLayers _sky, _floor, _air, _flight, _aim;
    ax::Rect _field;
    std::optional<SpellBurst> _selection;
    float _aimAge = 0;
    uint32_t _skySeed = 0;
    std::vector<Impact> _impacts;
    std::vector<Hit> _hits;
};

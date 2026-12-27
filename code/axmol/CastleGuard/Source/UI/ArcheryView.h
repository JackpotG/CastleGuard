#pragma once

#include "Battle/ArrowAim.h"
#include "Battle/CombatDamage.h"
#include "UI/GuardImpactView.h"

class PanelArt;

class ArcheryView
{
public:
    void init(ax::Node* field);
    void layout(const ax::Rect& bounds);
    void guide(const ArrowVolley& volley, const ax::Rect& reserved);
    void hideGuide();
    void guardImpact(MonsterGuard::Impact hit, ax::Vec2 center, float radius);
    void impact(MonsterInstanceId id, ax::Vec2 contact, ax::Vec2 travel, float radius, bool killed);
    void advance(float delta);
    void clear();

private:
    struct Impact
    {
        void paint() const;
        ax::Node* node = nullptr;
        ax::Sprite *light = nullptr, *shards = nullptr;
        MonsterInstanceId target = 0;
        float remaining = 0;
    };
    std::array<GuardImpactView, 8> _guards{};
    std::array<Impact, 10> _impacts;
    PanelArt* _guide = nullptr;
    ax::Rect _bounds;
};

class TutorialView
{
public:
    enum class Placement { Gate, Field };
    void init(ax::Node* hud, ax::Node* battle);
    void layout(const ax::Rect& viewport);
    void show(const char* message, Placement placement = Placement::Gate);

private:
    Placement _placement = Placement::Gate;
    ax::Node *_back = nullptr, *_guidance = nullptr;
    ax::Label* _lesson = nullptr;
    ax::Label *_lead = nullptr, *_line = nullptr;
    std::string _shown;
};

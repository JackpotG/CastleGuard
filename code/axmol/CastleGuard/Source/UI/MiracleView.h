#pragma once

#include "UI/EffectLayers.h"
#include "UI/MiracleMotion.h"

// 地面法印位于敌人之后，仅将命中点、冠印和飞屑送到敌人之前。
class MiracleView
{
public:
    void init(ax::Node* battleRoot);
    void layout(const ax::Rect& screen, ax::Vec2 mount);
    void play(oath::Miracles::Effect event, ax::Vec2 bow, ax::Vec2 focus, float direction,
              const oath::OathTuning& tuning, const oath::Miracles& powers);
    void hit(ax::Vec2 point) { _motion.hit(point); }
    void block(std::optional<float> x = {}) { _motion.block(x); }
    void advance(float seconds, const oath::Miracles& powers, ax::Vec2 focus, float radius);
    void clear();

private:
    void render();
    void clockFace();
    void pierce();
    void barrier();
    void mark();
    void volley();
    void impacts();

    MiracleMotion _motion;
    EffectLayers _floor, _front;
    ax::Rect _screen;
    ax::Vec2 _gate;
};

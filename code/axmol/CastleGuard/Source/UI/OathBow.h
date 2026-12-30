#pragma once

#include "UI/BowCaption.h"
#include "UI/BowAwakening.h"
#include "UI/BowLimbs.h"
#include "UI/BowOrbit.h"
#include "UI/BowRelease.h"
#include "UI/OathMount.h"

// 机座固定在城墙，弓身、弦和飞羽共用瞄准转轴。真实装填进度驱动整副弓和搭弦箭。
class OathBow
{
public:
    void init(ax::Node* world);
    void layout(ax::Vec2 pivot, float scale);
    ax::Node* createFlightLayer(ax::Node* projectiles) { return _caption.createFlightLayer(projectiles); }
    const bow_motion::Pose& update(float dt, bool audible, int tier, float heading,
                                   const BowPose& reload, std::optional<float> departingNock);
    ax::Rect captionBounds() const { return _caption.textBounds(); }
    void showCaption(float dt, bool show) { _caption.update(dt, show, _handoff.automatic()); }
    void release(float heading, float interval, bool divine) { _release.launch(heading, interval, _time, divine); }
    void setControl(bool automatic, bool crisis = false);
    bool automatic() const { return _handoff.automatic(); }
    void prepareReturn(bool mounted);
    void welcome();
    void endWelcome() { _awakening.clear(); }
    void silence();
    void bless();
    bool crisis() const { return _handoff.crisis(); }

private:
    void playMusic(bool playing);

    ax::Node *_root = nullptr, *_front = nullptr, *_rotor = nullptr;
    BowPart _blaze, _wave;
    OathMount _mount;
    BowLimbs _limbs;
    BowOrbit _orbit;
    BowRelease _release;
    BowCaption _caption;
    BowAwakening _awakening;
    bow_motion::Pose _pose{};
    bow_motion::Handoff _handoff;
    float _time = 0, _blessing = 0;
    bool _watchMusic = false;
    int _music = -1;
};

#pragma once

#include "UI/BowCaption.h"
#include "UI/BowLimbs.h"
#include "UI/BowOrbit.h"
#include "UI/BowRelease.h"
#include "UI/OathMount.h"

// 机座固定在城墙，弓身、弦和飞羽共用瞄准转轴。真实装填进度驱动整副弓和搭弦箭。
class OathBow
{
public:
    void init(ax::Node* world, ax::Node* battle);
    void layout(ax::Vec2 pivot, float scale);
    ax::Node* createFlightLayer(ax::Node* projectiles) { return _caption.createFlightLayer(projectiles); }
    const bow_motion::Pose& update(float dt, bool playing, int tier, bool automatic, float heading,
                                   const BowPose& reload, std::optional<float> departingNock);
    ax::Rect captionBounds() const { return _caption.textBounds(); }
    void showCaption(bool show) { _caption.update(show, _automatic, _elapsed); }
    void release(float heading, float interval, bool divine) { _release.launch(heading, interval, _time, divine); }
    void descend(bool crisis);
    void silence();
    void bless();
    bool crisis() const { return _crisis && _elapsed < _duration; }

private:
    void switchMode(bool automatic, bool crisis);
    void playMusic(bool playing);

    ax::Node *_root = nullptr, *_front = nullptr, *_rotor = nullptr;
    BowPart _blaze, _wave;
    OathMount _mount;
    BowLimbs _limbs;
    BowOrbit _orbit;
    BowRelease _release;
    BowCaption _caption;
    bow_motion::Pose _pose{};
    float _time = 0, _elapsed = 1, _duration = 0, _handoff = 1, _blessing = 0;
    bool _automatic = false, _crisis = false, _watchMusic = false;
    int _music = -1;
};

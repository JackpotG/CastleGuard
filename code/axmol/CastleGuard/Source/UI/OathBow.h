#pragma once

#include "UI/BowRelease.h"
#include "UI/OathMount.h"
#include <array>

// 机座保持水平。弓臂、弦、宝石、连同两翼共用唯一转轴。
class OathBow
{
public:
    void init(ax::Node* world);
    void layout(ax::Vec2 pivot, float scale);
    void update(float dt, bool visible, bool playing, int tier, bool automatic, float heading,
                float remaining, float duration);
    void release(float heading, float interval) { _release.launch(heading, interval, _time); }
    void descend(bool crisis);
    void silence();
    void bless();
    const char* transitionText() const;

private:
    void animateLight(float phase, float lift, const BowPose& pose);
    void switchMode(bool automatic, bool crisis);
    void playMusic(bool playing);

    ax::Node* _root = nullptr;
    ax::Node* _rotor = nullptr;
    ax::Sprite *_bow = nullptr, *_seal = nullptr, *_aura = nullptr;
    ax::Sprite *_blaze = nullptr, *_star = nullptr, *_wave = nullptr;
    ax::DrawNode* _sweep = nullptr;
    std::array<ax::Sprite*, 14> _motes{};
    OathMount _mount;
    BowRelease _release;
    float _time = 0, _elapsed = 0, _duration = 0, _deployment = 0, _from = 0, _blessing = 0;
    bool _automatic = false, _crisis = false, _watchMusic = false;
    int _music = -1, _drawFrame = -1;
};

#pragma once
#include "UI/BowLimbs.h"
#include "UI/OathMount.h"

// 钟楼内的机件展示。使用战场的弓臂和机架，不创建战斗实例或播放射击声音。
class WatchIllustration final : public ax::Node
{
public:
    static void place(ax::Node* parent, ax::Vec2 center, int tier);
private:
    bool initWithTier(int tier);
    void update(float dt) override;
    OathMount _mount;
    BowLimbs _bow;
    const bow_motion::Pose _display = bow_motion::Pose::sample(0, 0, BowPose::unloaded());
    ax::Node* _rotor = nullptr;
    int _tier = 0;
    float _time = 0;
};

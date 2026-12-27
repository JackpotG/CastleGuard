#pragma once

#include "UI/ArrowTrail.h"
#include <array>

// 与物理箭节点同寿命，第一次搭箭时才创建。头、杆、尾分层以免拉长箭镞或羽毛。
class OathArrow
{
public:
    void attach(ax::Node* parent);
    void nock(const bow_motion::Pose& pose, int count);
    void launch(bool divine, int count, float interval, bool critical);
    void travel(float dt, float distance);
    void hide();
    float departingNock() const;
    float flightAge() const { return _age; }

private:
    void shape(float power);
    void place();
    ax::Node* _art = nullptr;
    BowPart _head, _shaft, _tail, _lamp, _point, _spark, _lock;
    std::array<BowPart, 2> _stream;
    ArrowTrail _trail;
    bow_motion::Bolt _bolt;
    float _age = 0, _distance = 0, _power = 1;
    bool _divine = false, _critical = false;
};

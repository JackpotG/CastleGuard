#pragma once

#include "UI/BowPart.h"
#include <array>

// 弓座和底阵不随玩家瞄准转动。两条斜轨在最靠近箭路处收光，远近两段分层绘制。
class BowOrbit
{
public:
    void init(ax::Node* root);
    void update(const bow_motion::Pose& pose);

private:
    struct Band
    {
        void init(ax::Node* parent, bool cool);
        void update(const bow_motion::Pose& pose, bool cool, float center, float shards, float pulse, bool front);
        ax::DrawNode* line = nullptr;
        std::array<BowPart, 8> gems, chips, sparks;
        std::array<BowPart, 16> lights;
    };
    ax::Node* _dial = nullptr;
    std::array<ax::Node*, 2> _orbit{};
    BowPart _shade, _back, _outer, _inner, _crown, _rays, _aura, _altar, _seal, _glow;
    std::array<BowPart, 8> _clockLights;
    std::array<BowPart, 32> _dust;
    std::array<std::array<Band, 2>, 2> _bands;
};

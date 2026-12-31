#pragma once

#include "UI/StarReveal.h"
#include "axmol.h"

// 结算页和以后的战绩页共用的一颗评级星。点亮是切面金星，没拿到是暗色空槽；
// 本局新得的星按 StarReveal 的姿态重画：落下、落位时的光环与碎光、“新”标记。
// 只负责画，不判定、不播声音，也不保存任何评级状态。
class StarBadge : public ax::Node
{
public:
    static StarBadge* create(float radius);
    bool init(float radius);

    // 按姿态重画。lit 决定是金星还是空槽，空槽忽略姿态里的缩放和光效。
    void draw(bool lit, const star_reveal::Pose& pose = {});
    float radius() const { return _radius; }

private:
    float _radius = 34;
    ax::DrawNode* _slot = nullptr;  // 暗色空槽
    ax::DrawNode* _body = nullptr;  // 金星本体，随姿态缩放
    ax::DrawNode* _fx = nullptr;    // 光环与碎光，不随星体缩放
    ax::Node* _tag = nullptr;        // “新”标记
};

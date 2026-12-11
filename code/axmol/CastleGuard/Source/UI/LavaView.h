#pragma once

#include "Scene/LavaFlow.h"
#include "axmol.h"

#include <vector>

class IconView;

// 城墙外的熔岩带：一块静态的岩浆面，上面是会动的精灵——流纹滑动、浮渣漂移、气泡鼓起破裂、
// 火星飘散，外沿有岸石、火舌和一圈暖光。可独立创建和摆放；动画规则在 lava_flow::LavaFlow，
// 图形在 lava_art，这里只负责把模型状态逐帧写到精灵上。
// 坐标：本节点的原点是熔岩带左下角，子节点都用带内坐标。
class LavaView : public ax::Node
{
public:
    static LavaView* create();

    // 摆放熔岩带，band 是战场坐标下的矩形。高度不大于 0 表示没有熔岩：隐藏并停止动画。
    // 尺寸没变时只移动位置，不重建，动画不会被打断。
    void setBand(const ax::Rect& band);

    void update(float dt) override;

private:
    bool init() override;
    void rebuild(float width, float height);
    void apply();
    bool shownInHierarchy() const;

    lava_flow::LavaFlow _flow;
    ax::DrawNode* _body = nullptr;  // 静态岩浆面与外沿的焦土
    ax::Node* _surface = nullptr;   // 流纹、浮渣、气泡（在岩浆面上）
    ax::Node* _bank = nullptr;      // 岸石
    ax::Node* _flames = nullptr;    // 外沿的火舌（FlameView，用战场页里的火焰帧）
    ax::Node* _glow = nullptr;      // 外沿的暖光
    ax::Node* _embers = nullptr;    // 火星
    std::vector<IconView*> _strandViews, _crustViews, _bubbleViews, _emberViews, _glowViews;
    float _time = 0.0f;
};

#pragma once

#include "Scene/LavaFlow.h"
#include "axmol.h"

#include <vector>

class IconView;

// 城墙外的熔岩带：和战场地面持平的一道裂口——岩浆从地面的裂缝里涌出来、向外淌，前沿凹凸不齐，
// 边外有冷却壳和伸进地面的发光裂缝；近处藏在城墙脚下。没有高出地面的岸壁，怪物走过去脚下就是地面。
// 静态的岩浆面和前沿使用图集精灵；岩浆面上是会动的精灵：流纹滑动、浮渣漂移、气泡鼓起破裂、火星飘散，
// 这些元素按“近大远小”缩放并压扁成贴着地面的样子；前沿外有零星碎岩，暖光照亮前沿，也洒在城墙顶上。
// 可独立创建和摆放；动画规则在 lava_flow::LavaFlow，图形在 lava_art，深度规则在 ground_depth，
// 这里只负责把模型状态逐帧写到精灵上。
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
    ax::Size _bodySize;
    ax::Sprite* _body = nullptr;    // 静态岩浆面，河岸由 BattlefieldGround 摆放
    ax::Node* _surface = nullptr;   // 流纹、浮渣、气泡（在岩浆面上）
    ax::Node* _bank = nullptr;      // 前沿外零星的冷却碎岩
    ax::Node* _glow = nullptr;      // 前沿与城墙顶的暖光
    ax::Node* _embers = nullptr;    // 火星
    std::vector<IconView*> _strandViews, _crustViews, _bubbleViews, _emberViews, _glowViews;
    std::vector<IconView*> _spillViews;  // 洒在城墙顶上的暖光（盖在墙垛上，亮度随 _glowViews 起伏）
    float _bandHeight = 0.0f;            // 整条带的名义高度（熔岩宽度）；_flow 只管熔岩面，高度是前沿凹得最深处以下的部分
    float _time = 0.0f;
};

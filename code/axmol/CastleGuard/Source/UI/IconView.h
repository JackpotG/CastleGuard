#pragma once

#include "axmol.h"

#include <string>

// 一个可独立创建、摆放和显示的图标。以节点位置为图标中心；
// 优先显示图集精灵，图集不可用时回退到矢量原稿，所以缺图集也不会让界面空掉。
class IconView : public ax::Node
{
public:
    static IconView* create();

    // 显示指定帧（帧名见 IconFrames）。radius 是图标的半径，0 表示按登记的参考尺寸。
    // tint 对白色烘焙的帧（状态角标）是颜色，对其余帧只取透明度。参数不变时不做任何事。
    void show(const std::string& frame, float radius = 0.0f, const ax::Color4F& tint = ax::Color4F::WHITE);

    const std::string& frame() const { return _frame; }

private:
    bool init() override;

    ax::Sprite* _sprite = nullptr;
    ax::DrawNode* _vector = nullptr;  // 回退用，第一次需要时才创建
    std::string _frame;
    float _radius = -1.0f;
    ax::Color4F _tint = ax::Color4F::WHITE;
};

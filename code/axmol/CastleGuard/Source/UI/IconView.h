#pragma once

#include "axmol.h"

#include <string>

// 一个可独立创建、摆放和显示的图标。以节点位置为图标中心；
// 从图集加载精灵。帧缺失时，该部件隐藏并记录资源错误。
class IconView : public ax::Node
{
public:
    static IconView* create();
    // 圆形窗口内显示图案，外圈由调用方作为前景显示。
    static IconView* createCircular(float radius);

    // 显示指定帧（帧名见 IconFrames）。radius 是图标的半径，0 表示按登记的参考尺寸。
    // tint 对白色烘焙的帧（状态角标）是颜色，对其余帧只取透明度。参数不变时不做任何事。
    void show(const std::string& frame, float radius = 0.0f, const ax::Color4F& tint = ax::Color4F::WHITE);

    const std::string& frame() const { return _frame; }

private:
    bool init() override;

    ax::Sprite* _sprite = nullptr;
    ax::Node* _spriteParent = nullptr;
    std::string _frame;
    float _radius = -1.0f;
    ax::Color4F _tint = ax::Color4F::WHITE;
};

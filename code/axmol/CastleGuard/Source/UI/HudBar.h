#pragma once

#include "axmol.h"

// 一条横向进度条（城墙血条、Boss 血条、法力条）：底色 + 填充 + 四边描边，全部是纯色的精灵方块。
// 节点原点是条的左下角。只在比例、颜色或尺寸变化时才改精灵，所以每帧调用 setFill 也不产生任何绘制开销，
// 方块取自面板页图集的白色贴片（PanelArt::createSolid），同一条条的方块共用一张纹理，连续的方块合并成一次绘制。
class HudBar : public ax::Node
{
public:
    struct Style
    {
        ax::Color4F back;            // 底色
        ax::Color4F border;          // 描边色
        float borderWidth = 1.0f;    // 描边宽度，居中压在条的边缘上
        float fillInset = 0.0f;      // 填充距条边缘的内缩
    };

    static HudBar* create(const Style& style);

    void setBarSize(const ax::Size& size);
    // ratio 取 0 到 1。比例和颜色都没变时什么也不做。
    void setFill(float ratio, const ax::Color4F& color);

private:
    bool init(const Style& style);
    void applyGeometry();
    void applyFill();

    Style _style;
    ax::Size _size;
    float _ratio = 0.0f;
    ax::Color4F _fillColor = ax::Color4F::WHITE;
    ax::Sprite* _back = nullptr;
    ax::Sprite* _fill = nullptr;
    ax::Sprite* _edges[4] = {};  // 下、上、左、右
};

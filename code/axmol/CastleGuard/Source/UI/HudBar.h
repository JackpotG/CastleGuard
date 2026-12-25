#pragma once

#include "axmol.h"

// 城墙与首领的生命条、法力条共用这一组件，原点在左下角。
// 底色和填充复用面板白色贴片。普通边框用四条贴片，金属包边用王城图集。
// 包边只随尺寸重排，比例或颜色变化时仅更新填充。
class PanelArt;

class HudBar : public ax::Node
{
public:
    struct Style
    {
        ax::Color4F back;            // 底色
        ax::Color4F border;          // 描边色
        float borderWidth = 1.0f;    // 描边宽度，居中压在条的边缘上
        float fillInset = 0.0f;      // 填充距条边缘的内缩
        bool gilded = false;         // 金属包边从王城图集取样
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
    PanelArt* _rim = nullptr;
    ax::Sprite* _edges[4] = {};  // 下、上、左、右
};

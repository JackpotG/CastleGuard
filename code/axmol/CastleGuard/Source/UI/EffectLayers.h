#pragma once

#include "axmol.h"
#include <string>
#include <vector>

// 一个批次对应一个固定层级。每帧按绘制顺序借用精灵，结束后收回多出的部分。
class EffectLayers
{
public:
    void init(ax::Node* parent, int z);
    void draw(std::string_view key, ax::Vec2 position, float sx, float sy, float angle,
              float opacity, uint32_t tint = 0xffffff);
    void finish();
    void clear();

private:
    struct Part
    {
        ax::Sprite* sprite;
        std::string frame;
        float unit = 1;
    };
    ax::Node* _root = nullptr;
    std::vector<Part> _parts;
    size_t _used = 0, _visible = 0;
};

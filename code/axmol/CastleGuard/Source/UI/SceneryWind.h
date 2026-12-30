#pragma once

#include "axmol.h"

#include <vector>

// 同一阵风沿街巷和林道传递。精灵仍由原场景按脚底深度持有。
class SceneryWind
{
public:
    void tree(ax::Sprite* sprite);
    void shrub(ax::Sprite* sprite);
    void flag(ax::Node* parent, float x, float y, float scale, int side, int order = 0, uint8_t opacity = 255);
    void leaf(ax::Node* parent, float x, float y, float scale, int order = 0);
    void sample(float seconds) const;

    // 以画稿单位给出不同高度的侧移量，树根、旗杆固定。
    static float sway(float seconds, float phase, float height);
    static float wave(float seconds, float phase, float distance);

private:
    struct Surface
    {
        ax::Sprite* sprite;
        float phase;
    };
    struct Leaf
    {
        ax::Sprite* sprite;
        ax::Vec2 origin;
        float scale;
        float phase;
    };
    std::vector<Surface> _trees, _shrubs, _flags;
    std::vector<Leaf> _leaves;
};

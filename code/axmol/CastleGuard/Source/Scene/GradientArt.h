#pragma once

#include "axmol.h"

#include <cstdint>

// 熔岩与河岸这类“程序化原稿”共用的两个小工具：确定性随机数、竖直渐变的四边形。
namespace gradient_art
{
// 很小的确定性随机数（xorshift）：同样的种子每次给出同样的序列，所以同样的带尺寸每次画出一样的图。
struct Scatter
{
    uint32_t state;
    float next()
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return static_cast<float>(state >> 8) / 16777216.0f;
    }
};

// 竖直渐变的四边形：下沿 lowA/lowB，上沿 highA/highB，上下沿各自的高度可以不同（梯形）。
inline void verticalQuad(ax::DrawNode* node, float xa, float xb, float yLowA, float yLowB, float yHighA, float yHighB,
                         const ax::Color4F& lowA, const ax::Color4F& lowB, const ax::Color4F& highA,
                         const ax::Color4F& highB)
{
    const ax::Vec2 first[3] = {ax::Vec2(xa, yLowA), ax::Vec2(xb, yLowB), ax::Vec2(xb, yHighB)};
    const ax::Color4F firstColors[3] = {lowA, lowB, highB};
    const ax::Vec2 second[3] = {ax::Vec2(xa, yLowA), ax::Vec2(xb, yHighB), ax::Vec2(xa, yHighA)};
    const ax::Color4F secondColors[3] = {lowA, highB, highA};
    node->drawColoredTriangle(first, firstColors);
    node->drawColoredTriangle(second, secondColors);
}
}  // namespace gradient_art

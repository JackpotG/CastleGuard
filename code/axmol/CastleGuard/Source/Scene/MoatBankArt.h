#pragma once

#include "axmol.h"

#include <vector>

// 熔岩河的河岸：“熔岩河衔接版”背景的一部分（见 battlefield_art::drawGroundWithMoat）。
//
// 熔岩本身（岩浆面、流纹、气泡）在 lava_art / LavaView，河岸（岸线外的焦土、冷却岩、岩浆裂口）在这里。
// 两边共用同一条岸线（lava_art::edgeHeight），所以拼接处没有缝：熔岩画到岸线为止，河岸从岸线开始往外画。
//
// 河岸用和地面一样的画法：一块块平涂的多边形，没有细线、没有渐变的“笔刷”。上一版用细发光线织成蜂窝网，
// 和地面那些大块平涂的色块不是一个笔法，看着像盖在上面的一层；现在由外到内是几层越来越暗的焦土色块（泥土色过
// ground_tone，和地面同一个色调）、一圈棱角分明的冷却岩、几道又短又粗的岩浆裂口。
namespace moat_bank
{
// 河道在战场坐标里的位置：就是熔岩带的矩形。矩形为空表示没有河（没有熔岩时用原来的地面）。
struct Channel
{
    ax::Rect band = ax::Rect::ZERO;

    bool empty() const { return band.size.width <= 0.0f || band.size.height <= 0.0f; }
    // 岸线在战场横坐标 x 处的绝对高度。
    float edgeY(float x) const;
    // 点 p 是否落在河道里（含岸线外 margin 个单位的余量）：地面装饰要避开这里。
    bool covers(const ax::Vec2& p, float margin) const;
};

// 一块平涂的多边形，带的局部坐标（原点在熔岩带左下角），凸的三角形或四边形（DrawNode 按扇形剖分，凹的会画错）。
struct Piece
{
    enum class Kind
    {
        Belt,     // 焦土色块：贴着岸线的一层层泥土，越靠近熔岩越暗，外沿高低不齐
        Lip,      // 冷却岩：岸线上一圈棱角分明的暗色岩块，侧面深、顶面略亮
        Fissure,  // 岩浆裂口：从岸线伸进地里的短而粗的楔形，外层暗红、里层亮橙
    };
    Kind kind;
    std::vector<ax::Vec2> points;
    ax::Color4F color;
};

// 河岸的全部多边形，按绘制顺序排好（先焦土，再冷却岩，最后裂口，先画的在下）。纯数据：同样的带尺寸总是同样的结果。
std::vector<Piece> pieces(float width, float bandHeight);

// 把河岸画进 node（战场坐标）：河床、焦土、岸线上的暖光、冷却岩、裂口。
void draw(ax::DrawNode* node, const ax::Rect& band);
}  // namespace moat_bank

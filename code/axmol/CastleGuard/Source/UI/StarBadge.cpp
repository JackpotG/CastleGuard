#include "UI/StarBadge.h"

#include "UI/KingdomArt.h"

#include <algorithm>
#include <array>
#include <cmath>

using namespace ax;

namespace
{
constexpr float PI = 3.14159265f;
constexpr float INNER = .47f;  // 内顶点与外顶点的半径比
constexpr int POINTS = 10;     // 五个尖角，外内顶点交替

const Color4F GILT_LIGHT(1.f, .93f, .60f, 1.f), GILT_DARK(.84f, .52f, .12f, 1.f);
const Color4F EDGE(.37f, .17f, .06f, 1.f), PEARL(1.f, 1.f, .96f, 1.f);
const Color4F HALO(1.f, .85f, .42f, 1.f);
const Color4F SLOT_FILL(.075f, .13f, .17f, .86f), SLOT_RIM(.78f, .62f, .30f, .5f);

std::array<Vec2, POINTS> outline(float radius)
{
    std::array<Vec2, POINTS> points;
    for (int i = 0; i < POINTS; ++i)
    {
        const float r = i % 2 == 0 ? radius : radius * INNER;
        const float angle = PI / 2 + float(i) * PI / 5;  // 第 0 个外顶点朝上
        points[i] = {r * std::cos(angle), r * std::sin(angle)};
    }
    return points;
}

Color4F mix(const Color4F& a, const Color4F& b, float t)
{
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, 1.f};
}

Color4F faded(Color4F color, float alpha)
{
    color.a *= std::clamp(alpha, 0.f, 1.f);
    return color;
}

// 十个三角面各自迎光不同：光从左上来，迎光的亮、背光的暗，缩小后仍是一颗有体积的金星。
void drawLit(DrawNode* art, float radius, float alpha)
{
    const auto points = outline(radius);
    for (int i = 0; i < POINTS; ++i)
    {
        const float facing = std::cos(PI / 2 + (float(i) + .5f) * PI / 5 - PI * .75f);
        const Vec2 face[3] = {Vec2::ZERO, points[i], points[(i + 1) % POINTS]};
        art->drawSolidPoly(face, 3, faded(mix(GILT_DARK, GILT_LIGHT, (facing + 1.f) * .5f), alpha), 0, {}, true);
    }
    art->drawPoly(points.data(), POINTS, true, faded(EDGE, alpha), std::max(1.5f, radius * .07f));
    const float g = radius * .1f;
    const Vec2 glint[4] = {{-radius * .12f, radius * .44f}, {-radius * .12f + g, radius * .34f},
                           {-radius * .12f, radius * .24f}, {-radius * .12f - g, radius * .34f}};
    art->drawSolidPoly(glint, 4, faded(PEARL, alpha * .85f), 0, {}, true);
}

void drawSlot(DrawNode* art, float radius)
{
    const auto points = outline(radius);
    for (int i = 0; i < POINTS; ++i)
    {
        const Vec2 face[3] = {Vec2::ZERO, points[i], points[(i + 1) % POINTS]};
        art->drawSolidPoly(face, 3, SLOT_FILL, 0, {}, true);
    }
    art->drawPoly(points.data(), POINTS, true, SLOT_RIM, std::max(1.2f, radius * .05f));
}

// 落位的一击：一圈向外扩散的光环，六颗小菱形碎光沿放射方向飞出并变小变淡。
void drawImpact(DrawNode* art, float radius, float halo, float burst)
{
    if (halo >= 0)
    {
        const float fade = std::pow(1.f - halo, 1.5f);
        art->drawCircle(Vec2::ZERO, radius * (1.f + 1.5f * halo), 0, 48, false, faded(HALO, .8f * fade),
                        std::max(1.5f, radius * .09f * (1.f - halo * .5f)));
        art->drawSolidCircle(Vec2::ZERO, radius * (.9f + .5f * halo), 0, 32, faded(HALO, .22f * fade));
    }
    if (burst >= 0)
    {
        const float out = 1.f - std::pow(1.f - burst, 2.f);  // 先快后慢地飞出
        for (int i = 0; i < 6; ++i)
        {
            const float angle = PI / 6 + float(i) * PI / 3;
            const float distance = radius * (.8f + 1.5f * out);
            const float size = radius * .15f * (1.f - burst * .65f);
            const Vec2 c(distance * std::cos(angle), distance * std::sin(angle));
            const Vec2 diamond[4] = {{c.x, c.y + size * 1.5f}, {c.x + size, c.y}, {c.x, c.y - size * 1.5f},
                                     {c.x - size, c.y}};
            art->drawSolidPoly(diamond, 4, faded(i % 2 ? PEARL : HALO, 1.f - burst), 0, {}, true);
        }
    }
}
}  // namespace

StarBadge* StarBadge::create(float radius)
{
    auto* badge = new (std::nothrow) StarBadge();
    if (badge && badge->init(radius))
    {
        badge->autorelease();
        return badge;
    }
    AX_SAFE_DELETE(badge);
    return nullptr;
}

bool StarBadge::init(float radius)
{
    if (!Node::init()) return false;
    _radius = radius;
    _slot = DrawNode::create();
    addChild(_slot, 0);
    _body = DrawNode::create();
    addChild(_body, 1);
    _fx = DrawNode::create();
    addChild(_fx, 2);

    // “新”标记：右上角一枚红底小牌，只在本局新得的星落位后出现。
    _tag = Node::create();
    _tag->setPosition(radius * .92f, radius * .86f);
    auto* plate = DrawNode::create();
    plate->drawSolidRect({-14, -12}, {14, 12}, Color4F(.72f, .16f, .13f, 1.f));
    plate->drawRect({-14, -12}, {14, 12}, Color4F(1.f, .85f, .55f, 1.f), 1.5f);
    _tag->addChild(plate, 0);
    KingdomArt::label(_tag, "新", 0, 1, 18, Color4B(255, 240, 203, 255), 1);
    _tag->setVisible(false);
    addChild(_tag, 3);
    return true;
}

void StarBadge::draw(bool lit, const star_reveal::Pose& pose)
{
    _slot->clear();
    _body->clear();
    _fx->clear();
    // 没拿到的星是暗色空槽；新得的星落下前，空槽也留着，让落点一直看得见。
    if (!lit || pose.alpha < 1.f) drawSlot(_slot, _radius);
    if (!lit)
    {
        _tag->setVisible(false);
        return;
    }
    // 星体单独缩放，光环和碎光不跟着一起放大。
    _body->setScale(pose.scale);
    if (pose.alpha > 0.f) drawLit(_body, _radius, pose.alpha);
    drawImpact(_fx, _radius, pose.halo, pose.burst);
    _tag->setVisible(pose.tag);
    _tag->setScale(1.f + std::max(0.f, pose.scale - 1.f) * 1.5f);
}

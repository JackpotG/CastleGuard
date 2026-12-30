#include "UI/BowString.h"

using namespace ax;
using namespace bow_motion;

namespace
{
constexpr int sections = 16;  // 每侧分段数，弦心和两端均有共用顶点。
constexpr float artworkLength = 100.f;  // bow-art.cjs 的弦心到弦钉，图集还含末端余光。
}

void BowString::Ribbon::init(Node* parent, std::string_view layer)
{
    sprite = KingdomArt::place(parent, layer);
    if (!sprite->isVisible() || !sprite->getTexture())
    {
        sprite = nullptr;
        return;
    }
    const float scale = sprite->getScaleX();
    const auto size = sprite->getContentSize();
    const auto pivot = sprite->getAnchorPointInPoints();
    top = (size.height - pivot.y) * scale;
    bottom = -pivot.y * scale;
    sprite->setAnchorPoint(Vec2::ZERO);
    sprite->setScale(1);

    // 图集只画了右半弦。左右镜像在同一列汇合，弦心没有接缝或重叠加亮。
    const auto& quad = sprite->getQuad();
    std::array<V3F_C4B_T2F, 2 * (2 * sections + 1)> vertices{};
    std::array<unsigned short, 12 * sections> indices{};
    for (int i = 0; i <= 2 * sections; ++i)
    {
        const float u = float(std::abs(i - sections)) / sections;
        const float tex = (pivot.x + u * artworkLength / scale) / size.width;
        vertices[2*i] = quad.bl;
        vertices[2*i+1] = quad.tl;
        vertices[2*i].texCoords = quad.bl.texCoords.lerp(quad.br.texCoords, tex);
        vertices[2*i+1].texCoords = quad.tl.texCoords.lerp(quad.tr.texCoords, tex);
        if (i == 2 * sections) break;
        const int order[] = {0, 2, 1, 1, 2, 3};
        for (int j = 0; j < 6; ++j) indices[6*i+j] = static_cast<unsigned short>(2*i + order[j]);
    }
    // Sprite 接管一份网格副本。每帧只改位置，无须重建图集坐标和索引。
    PolygonInfo mesh;
    mesh.setTriangles({vertices.data(), indices.data(), vertices.size(), indices.size()});
    sprite->setPolygonInfo(mesh);
}

void BowString::Ribbon::update(const Pose& v, float alpha)
{
    if (!sprite) return;
    sprite->setVisible(alpha > .004f);
    if (alpha <= .004f) return;
    const auto opacity = static_cast<uint8_t>(255 * saturate(alpha));
    if (sprite->getOpacity() != opacity) sprite->setOpacity(opacity);
    auto* vertices = sprite->getPolygonInfo().triangles.verts;
    for (int i = -sections; i <= sections; ++i)
    {
        const float u = float(std::abs(i)) / sections;
        const float x = v.tipX * i / sections, y = -v.string.depth(u);
        const float slope = v.string.slope(u) / v.tipX;
        const float length = std::sqrt(1 + slope*slope);
        // 沿法线铺开画稿的厚度。左右弦在箭槽处共享一条竖边，保持连续。
        const float nx = i == 0 ? 0 : (i < 0 ? -slope : slope) / length;
        const float ny = i == 0 ? length : 1 / length;
        const int index = 2 * (i + sections);
        vertices[index].vertices.set(x + nx * bottom, y + ny * bottom, 0);
        vertices[index+1].vertices.set(x + nx * top, y + ny * top, 0);
    }
}

void BowString::init(Node* body)
{
    _root = Node::create();
    body->addChild(_root, -1);
    _cord.init(_root, "oath-string-0");
    _light.init(_root, "oath-string-1");
    for (auto& star : _stars) star.init(_root, "oath-star");
    for (auto& pulse : _pulses) pulse.init(_root, "oath-glow-ice");
}

void BowString::update(const Pose& v)
{
    _root->setScale(v.sx, v.sy);
    _cord.update(v);
    _light.update(v, v.open);
    const float u = cycle(v.time * .5f + .13f);
    const float wave = saturate(v.age / .19f);
    const bool released = wave < 1;
    const float portion = released ? wave : .91f - .82f * u;
    const float intensity = v.open * (released ? std::sin(pi * wave)
        : ease(.16f, 1, v.draw) * v.load * std::sin(pi * u));
    const float x = v.tipX * portion, y = v.string.depth(portion);
    const float angle = std::atan2(v.string.slope(portion), v.tipX);
    for (int i = 0; i < 2; ++i)
    {
        const float sign = i ? 1.f : -1.f;
        _pulses[i].show(sign * x, y, 1, .27f, sign * angle, intensity * .77f);
        _stars[i].star(sign * x, y, released ? 4.4f : 3.6f, intensity);
    }
}

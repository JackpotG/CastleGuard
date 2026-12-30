#include "UI/SceneryWind.h"
#include "UI/KingdomArt.h"

#include <algorithm>
#include <array>
#include <cmath>

using namespace ax;

namespace
{
constexpr int slices = 10;
constexpr float tau = 6.2831853f;

float phaseAt(float x, float y)
{
    return -.009f * x + .006f * y;
}

float breeze(float seconds, float phase)
{
    return .72f * std::sin(1.47f * seconds + phase) + .28f * std::sin(2.89f * seconds + phase * 2.4f);
}

// 沿受力方向分段，共用边上的顶点。保留原图集锚点和缩放，只在安装时分配网格。
void divide(Sprite* sprite, bool vertical)
{
    const auto& q = sprite->getQuad();
    std::array<V3F_C4B_T2F, 2 * (slices + 1)> vertices{};
    std::array<unsigned short, 6 * slices> indices{};
    for (int i = 0; i <= slices; ++i)
    {
        const float u = float(i) / slices;
        const auto edge = [&](const auto& a, const auto& b) {
            auto v = a;
            v.texCoords = a.texCoords.lerp(b.texCoords, u);
            v.vertices = a.vertices.lerp(b.vertices, u);
            return v;
        };
        vertices[2*i] = edge(q.bl, vertical ? q.tl : q.br);
        vertices[2*i+1] = vertical ? edge(q.br, q.tr) : edge(q.tl, q.tr);
        if (i == slices) break;
        constexpr int order[] = {0, 1, 2, 2, 1, 3};
        for (int j = 0; j < 6; ++j)
            indices[i*6+j] = static_cast<unsigned short>(2*i + order[vertical ? j : 5-j]);
    }
    PolygonInfo mesh;
    mesh.setTriangles({vertices.data(), indices.data(), vertices.size(), indices.size()});
    sprite->setPolygonInfo(mesh);
}
}

float SceneryWind::sway(float seconds, float phase, float height)
{
    // 下段留给树干。上部枝叶挠度逐渐增大，梢端比低枝晚约 0.2 秒。
    const float u = std::clamp((height - .2f) / .8f, 0.f, 1.f);
    const float t = seconds - .24f * u;
    return u * u * (4.7f * breeze(t, phase) + .65f * std::sin(t * 4.2f + phase * 5.f));
}

float SceneryWind::wave(float seconds, float phase, float distance)
{
    const float u = distance;
    const float fold = tau * (seconds / 1.45f - .92f * u) + phase;
    return u * ((5.4f + 1.7f * breeze(seconds, phase)) * std::sin(fold) + 1.55f * std::sin(2 * fold));
}

void SceneryWind::tree(Sprite* sprite)
{
    if (!sprite->isVisible()) return;
    divide(sprite, true);
    _trees.push_back({sprite, phaseAt(sprite->getPositionX(), sprite->getPositionY())});
}

void SceneryWind::shrub(Sprite* sprite)
{
    _shrubs.push_back({sprite, phaseAt(sprite->getPositionX(), sprite->getPositionY())});
}

void SceneryWind::flag(Node* parent, float x, float y, float scale, int side, int order, uint8_t opacity)
{
    auto* cloth = KingdomArt::place(parent, "pennant", x + scale, y + 107 * scale, order);
    if (!cloth->isVisible()) return;
    const float unit = cloth->getScale() * scale;
    cloth->setScale(unit * side, unit);
    cloth->setOpacity(opacity);
    divide(cloth, false);
    _flags.push_back({cloth, phaseAt(x, y)});
}

void SceneryWind::leaf(Node* parent, float x, float y, float scale, int order)
{
    auto* sprite = KingdomArt::place(parent, "wind-leaf", x, y, order);
    _leaves.push_back({sprite, {x,y}, scale, std::abs(phaseAt(x,y))});
}

void SceneryWind::sample(float seconds) const
{
    for (auto [sprite,phase] : _trees)
    {
        auto* v = sprite->getPolygonInfo().triangles.verts;
        const float w = sprite->getContentSize().width;
        for (int i = 0; i <= slices; ++i)
        {
            const float dx = .009f * w * sway(seconds, phase, float(i) / slices);
            v[2*i].vertices.x = dx;
            v[2*i+1].vertices.x = w + dx;
        }
    }
    for (auto [sprite,phase] : _shrubs)
        sprite->setSkewX(3.2f * breeze(seconds, phase));
    for (auto [sprite,phase] : _flags)
    {
        auto* v = sprite->getPolygonInfo().triangles.verts;
        const float h = sprite->getContentSize().height;
        for (int i = 0; i <= slices; ++i)
        {
            const float dy = h / 39.5f * wave(seconds, phase, float(i) / slices);
            v[2*i].vertices.y = dy;
            v[2*i+1].vertices.y = h + dy;
        }
    }
    for (const auto& leaf : _leaves)
    {
        const float p = leaf.phase;
        const float u = std::fmod(seconds / (5.2f + std::sin(p * 4)) + p * .61f, 1.f);
        const float a = tau * u * 1.55f + p;
        const float x = u * 43 + std::sin(a) * 11;
        const float y = -u * 69 + 4 * std::cos(a);
        auto* sprite = leaf.sprite;
        sprite->setPosition(leaf.origin + Vec2(x,y) * leaf.scale);
        sprite->setRotation(38 * std::sin(a) - 10);
        sprite->setScale(.44f * leaf.scale, .44f * leaf.scale * std::cos(a * 2));
        sprite->setOpacity(static_cast<uint8_t>(193 * std::min({1.f, u * 6, (1-u) * 5})));
    }
}

#include "UI/BowOrbit.h"

using namespace ax;
using namespace bow_motion;

void BowOrbit::init(Node* root)
{
    _shade.init(root, "oath-shade", -8);
    _dial = Node::create();
    root->addChild(_dial, -7);
    _back.init(_dial, "oath-dial-back");
    _outer.init(_dial, "oath-dial-outer", 1);
    _inner.init(_dial, "oath-dial-inner", 2);
    for (auto& light : _clockLights) light.init(_dial, "oath-star", 3);
    _rays.init(root, "oath-rays", -5);
    _crown.init(root, "oath-crown", -4);
    _aura.init(root, "aura", -3);
    _altar.init(root, "oath-altar", 1);
    _seal.init(root, "seal", 1);
    _glow.init(root, "oath-glow-ice", 1);
    for (int layer = 0; layer < 2; ++layer)
    {
        _orbit[layer] = Node::create();
        root->addChild(_orbit[layer], layer ? 3 : -6);
        for (int i = 0; i < 2; ++i) _bands[layer][i].init(_orbit[layer], i == 0);
    }
    for (auto& star : _dust) star.init(root, "oath-star", 3);
}

void BowOrbit::Band::init(Node* parent, bool cool)
{
    line = DrawNode::create();
    parent->addChild(line);
    for (auto& light : lights) light.init(parent, "oath-star", 1);
    for (auto& crystal : gems) crystal.init(parent, cool ? "oath-shard" : "oath-flake", 2);
    if (cool)
    {
        for (auto& chip : chips) chip.init(parent, "oath-flake", 2);
        for (auto& spark : sparks) spark.init(parent, "oath-star", 2);
    }
}

void BowOrbit::Band::update(const Pose& v, bool cool, float center, float shards, float pulse, bool front)
{
    line->clear();
    const float turn = (cool ? 1.f : -1.f) * v.time * tau / 24 + (cool ? 0 : .37f);
    const float r = (cool ? 114 : 118) * (.68f + .32f * shards + .014f * pulse);
    const auto point = [=](float angle) {
        const float x = std::cos(angle) * r;
        return Vec2(x, 4 - center - std::sin(angle) * (cool ? 48 : 36) - (cool ? .17f : -.16f) * x);
    };
    auto a = point(turn);
    for (int i = 0; i < 48; ++i)
    {
        const float angle = turn + i * tau / 48;
        const auto b = point(angle + tau / 48);
        const float z = std::sin(angle);
        const float side = ease(31, 108, std::abs((a.x + b.x) / 2));
        // 同一轨道的前后两段在交点短暂交叠，过翼时不会逐颗跳层。
        const float ahead = ease(-.12f, .12f, .5f * (z + std::sin(angle + tau / 48)));
        const float alpha = shards * (front ? ahead : 1 - ahead) * (.08f + .87f * side) * (cool ? 1.f : .79f);
        const Color4F color = cool ? Color4F(1, .94f, .67f, alpha) : Color4F(.61f, .98f, 1, alpha);
        if (alpha > .004f)
        {
            const Color4F halo = cool ? Color4F(1, .67f, .23f, alpha * .38f) : Color4F(.016f, .72f, .78f, alpha * .26f);
            line->drawSegment(a, b, 1.15f + .85f * pulse, halo);
            line->drawSegment(a, b, cool ? .52f : .325f, color);
        }
        if (!(i % 3)) lights[i / 3].star(a.x, -a.y, 2.05f + 1.8f * pulse, alpha);
        if (!(i % 6))
        {
            const float clear = ease(38, 89, std::abs(a.x));
            const float depth = ease(-.17f, .17f, z);
            const float visibility = shards * clear * (front ? depth : .89f * (1 - depth));
            const float bob = std::sin(v.time * tau / 3 + 4 * angle);
            const float size = (cool ? .67f : .41f) * (.94f + .18f * z + .1f * pulse);
            const float tilt = .42f * std::cos(angle) + .21f * bob;
            gems[i / 6].show(a.x, -a.y + 3 * bob, size, size, tilt, visibility);
            if (cool)
            {
                chips[i / 6].show(a.x + 6, -a.y - 8 + 2 * bob, size * .35f, size * .35f, tilt + .32f, visibility * .94f);
                const float u = cycle(v.time * .5f + angle * 2 / pi);
                sparks[i / 6].star(a.x + 6 * std::sin(angle * 4), -a.y - 13 * u, 1.8f, visibility * std::sin(u * pi));
            }
        }
        a = b;
    }
}

void BowOrbit::update(const Pose& v)
{
    const float write = ease(.22f, .8f, v.p);
    const float shards = ease(.41f, .94f, v.p);
    const float strike = ease(0, .06f, v.age) * (1 - ease(.065f, .31f, v.age));
    const float pulse = saturate(.82f * strike + .63f * flare(v.p, .28f, .98f));
    const float cy = -10.5f - v.wings * .29f;
    const float radius = write * (.78f + .019f * pulse + .008f * v.follow);
    _shade.show(0, -7, 1, 1, 0, .195f * v.lift + .07f * v.flash);
    _dial->setVisible(write > 0);
    if (write > 0)
    {
        _dial->setScale(radius, radius * .83f);
        _dial->setPositionY(-cy);
        _back.show(0, 0, 1, 1, 0, write);
        _outer.show(0, 0, 1, 1, v.time * tau / 24, write * write);
        _inner.show(0, 0, 1, 1, -v.time * tau / 48, write * ease(.2f, .9f, write));
        const float u = cycle(v.time * .5f);
        for (int i = 0; i < 8; ++i)
        {
            const float a = tau * (i / 8.f - v.time / 48);
            const float x = 67 * u, y = 67 * (u - 1);
            _clockLights[i].star(x * std::cos(a) - y * std::sin(a), y * std::cos(a) + x * std::sin(a),
                                 1.65f + 1.64f * pulse, write * std::sin(pi * u));
        }
    }
    _crown.show(0, -.29f * v.wings, 1, 1, 0, ease(.42f, .99f, v.lift));
    _rays.show(0, 0, 1, 1, 0, v.flash);
    _aura.show(0, -9 * v.lift, .86f - .06f * v.lift, .86f - .08f * v.lift, 0, .76f - .32f * v.lift);
    const float shown = ease(.36f, .79f, v.p);
    _altar.show(0, 0, 1, 1, 0, shown);
    _seal.show(0, 50, .91f, .41f, 0, .93f * shown);
    _glow.show(0, 64, 4.15f, .55f, 0, .23f * strike * shown);
    for (int layer = 0; layer < 2; ++layer)
    {
        _orbit[layer]->setVisible(shards > 0);
        if (shards > 0)
            for (int i = 0; i < 2; ++i) _bands[layer][i].update(v, i == 0, cy, shards, pulse, layer != 0);
    }
    for (int i = 0; i < int(_dust.size()); ++i)
    {
        const float u = cycle(v.time * (2 + i % 3) / 6 + i * .633f);
        const float x = std::sin(i * 8.31f) * 114 + 4 * std::sin(i + v.time * tau / 3);
        const float y = std::abs(x) * .16f + 19 - u * (79 + 50 * v.lift);
        _dust[i].star(x, y, (i % 3 ? 1.1f : 2.25f) + 1.45f * v.flash,
                      std::sin(pi * u) * (.23f + .55f * v.lift + .22f * v.flash));
    }
}

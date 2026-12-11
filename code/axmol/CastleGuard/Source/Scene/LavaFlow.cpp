#include "Scene/LavaFlow.h"

#include <algorithm>
#include <cmath>

namespace lava_flow
{
namespace
{
constexpr float PI = 3.14159265f;
// 流纹与浮渣原稿的名义尺寸，出界判断用。
constexpr float STRAND_HALF_LENGTH = 75.0f;
constexpr float CRUST_HALF_WIDTH = 30.0f;
// 单帧最长推进时间，切后台回来不会让元素一步跳很远。
constexpr float MAX_STEP = 0.1f;

// 中间快、贴岸慢：岸边摩擦大。lane 取 0.55 到 1。
float laneSpeedFactor(float y, float height)
{
    const float t = height > 0.0f ? std::clamp(y / height, 0.0f, 1.0f) : 0.5f;
    return 0.55f + 0.45f * std::sin(PI * t);
}
}  // namespace

int LavaFlow::strandCount(float width, float height)
{
    if (width <= 0.0f || height <= 0.0f) return 0;
    return std::clamp(static_cast<int>(std::lround(width * height / 9000.0f)), 2, 12);
}

int LavaFlow::crustCount(float width, float height)
{
    if (width <= 0.0f || height <= 0.0f) return 0;
    return std::clamp(static_cast<int>(std::lround(width * height / 16000.0f)), 2, 7);
}

int LavaFlow::bubbleCount(float width, float height)
{
    if (width <= 0.0f || height <= 0.0f) return 0;
    return std::clamp(static_cast<int>(std::lround(width * height / 10000.0f)), 3, 10);
}

int LavaFlow::emberCapacity(float width, float height)
{
    return bubbleCount(width, height) * 4 + 12;
}

float LavaFlow::sizeFactor() const
{
    return std::clamp(_height / 120.0f, 0.55f, 1.0f);
}

float LavaFlow::edgeFade(float x) const
{
    if (_width <= 0.0f) return 0.0f;
    const float t = std::clamp(std::min(x, _width - x) / EDGE_FADE, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

float LavaFlow::random01()
{
    // xorshift32：够用、可重复。取高 24 位做 [0, 1)。
    _state ^= _state << 13;
    _state ^= _state >> 17;
    _state ^= _state << 5;
    return static_cast<float>(_state >> 8) / 16777216.0f;
}

void LavaFlow::reset(float width, float height, uint32_t seed)
{
    _width = std::max(0.0f, width);
    _height = std::max(0.0f, height);
    _time = 0.0f;
    _ambientTimer = 0.0f;
    _state = seed != 0 ? seed : 1u;
    _strands.clear();
    _crusts.clear();
    _bubbles.clear();
    _embers.clear();
    if (_width <= 0.0f || _height <= 0.0f)
    {
        _width = _height = 0.0f;
        return;
    }

    const float margin = std::min(8.0f, _height * 0.15f);
    const float factor = sizeFactor();

    const int strands = strandCount(_width, _height);
    const float strandSlot = (_height - 2.0f * margin) / static_cast<float>(strands);
    for (int i = 0; i < strands; ++i)
    {
        Strand strand;
        strand.variant = (i + static_cast<int>(random01() * STRAND_VARIANTS)) % STRAND_VARIANTS;
        strand.baseY = margin + (static_cast<float>(i) + 0.5f + randomRange(-0.2f, 0.2f)) * strandSlot;
        strand.y = strand.baseY;
        strand.x = randomRange(0.0f, _width);
        strand.length = randomRange(0.7f, 1.3f);
        strand.speed = randomRange(16.0f, 34.0f) * laneSpeedFactor(strand.baseY, _height);
        strand.phase = randomRange(0.0f, 2.0f * PI);
        _strands.push_back(strand);
    }

    const int crusts = crustCount(_width, _height);
    const float crustSlot = (_height - 2.0f * margin) / static_cast<float>(crusts);
    for (int i = 0; i < crusts; ++i)
    {
        Crust crust;
        crust.variant = (i + static_cast<int>(random01() * CRUST_VARIANTS)) % CRUST_VARIANTS;
        crust.baseY = margin + (static_cast<float>(i) + 0.5f + randomRange(-0.25f, 0.25f)) * crustSlot;
        crust.y = crust.baseY;
        crust.x = randomRange(0.0f, _width);
        crust.scale = randomRange(0.8f, 1.25f) * factor;
        crust.speed = randomRange(5.0f, 11.0f) * laneSpeedFactor(crust.baseY, _height);
        crust.phase = randomRange(0.0f, 2.0f * PI);
        _crusts.push_back(crust);
    }

    // 气泡错开登场：每个先等一段随机时间。
    _bubbles.resize(static_cast<size_t>(bubbleCount(_width, _height)));
    for (auto& bubble : _bubbles)
    {
        bubble.stage = BubbleStage::Waiting;
        bubble.age = 0.0f;
        bubble.duration = randomRange(0.0f, 1.8f);
    }

    _embers.assign(static_cast<size_t>(emberCapacity(_width, _height)), Ember{});
}

void LavaFlow::placeBubble(Bubble& bubble)
{
    const float marginX = std::min(16.0f, _width * 0.1f);
    const float marginY = std::min(10.0f, _height * 0.2f);
    bubble.stage = BubbleStage::Growing;
    bubble.x = randomRange(marginX, _width - marginX);
    bubble.y = randomRange(marginY, _height - marginY);
    bubble.size = randomRange(0.55f, 1.25f) * sizeFactor();
    bubble.age = 0.0f;
    bubble.duration = randomRange(0.9f, 1.6f);
}

void LavaFlow::spawnEmber(float x, float y, float upward)
{
    for (auto& ember : _embers)
    {
        if (ember.alive) continue;
        ember.alive = true;
        ember.x = x;
        ember.y = y;
        ember.vx = randomRange(-14.0f, 14.0f);
        ember.vy = randomRange(20.0f, 46.0f) + upward;
        ember.age = 0.0f;
        ember.life = randomRange(0.7f, 1.6f);
        ember.size = randomRange(0.6f, 1.2f);
        return;
    }
}

void LavaFlow::step(float dt)
{
    if (_width <= 0.0f || dt <= 0.0f) return;
    dt = std::min(dt, MAX_STEP);
    _time += dt;
    const float factor = sizeFactor();

    for (auto& strand : _strands)
    {
        strand.x += strand.speed * dt;
        const float half = STRAND_HALF_LENGTH * strand.length;
        if (strand.x - half > _width) strand.x = -half - randomRange(0.0f, 40.0f);
        strand.y = strand.baseY + std::sin(_time * 0.9f + strand.phase) * 2.0f * factor;
    }
    for (auto& crust : _crusts)
    {
        crust.x += crust.speed * dt;
        const float half = CRUST_HALF_WIDTH * crust.scale;
        if (crust.x - half > _width) crust.x = -half - randomRange(0.0f, 40.0f);
        crust.y = crust.baseY + std::sin(_time * 0.6f + crust.phase) * 2.5f * factor;
        crust.tilt = std::sin(_time * 0.5f + crust.phase * 1.7f) * 4.0f;
    }

    for (auto& bubble : _bubbles)
    {
        bubble.age += dt;
        if (bubble.age < bubble.duration) continue;
        switch (bubble.stage)
        {
        case BubbleStage::Waiting:
            placeBubble(bubble);
            break;
        case BubbleStage::Growing:
        {
            bubble.stage = BubbleStage::Popping;
            bubble.age = 0.0f;
            bubble.duration = POP_TIME;
            const int sparks = 2 + static_cast<int>(random01() * 3.0f);
            for (int i = 0; i < sparks; ++i) spawnEmber(bubble.x, bubble.y, 14.0f);
            break;
        }
        case BubbleStage::Popping:
            bubble.stage = BubbleStage::Waiting;
            bubble.age = 0.0f;
            bubble.duration = randomRange(0.3f, 1.6f);
            break;
        }
    }

    // 偶尔自己冒一颗火星，不等气泡破裂。
    _ambientTimer -= dt;
    while (_ambientTimer <= 0.0f)
    {
        spawnEmber(randomRange(0.0f, _width), randomRange(_height * 0.25f, _height), 0.0f);
        _ambientTimer += randomRange(0.5f, 1.5f) * 150.0f / _width;
    }

    for (auto& ember : _embers)
    {
        if (!ember.alive) continue;
        ember.age += dt;
        if (ember.age >= ember.life)
        {
            ember.alive = false;
            continue;
        }
        ember.x += ember.vx * dt;
        ember.y += ember.vy * dt;
        ember.vy *= 1.0f - 0.35f * dt;  // 越飘越慢
    }
}
}  // namespace lava_flow

#include "Scene/MoatArt.h"

#include "Scene/GroundArt.h"
#include "Scene/LavaArt.h"
#include "Scene/MoatBankArt.h"

#include <array>
#include <cmath>

using namespace ax;

namespace moat_art
{
namespace
{
constexpr float WIDTH = ground_art::WIDTH + 2.0f * OVERSCAN;
constexpr float MARGIN = 3.0f;
constexpr float TOP_ROOM = 61.0f;
constexpr float BOTTOM = -8.0f;
// 生产宽度为 40、80、120，减掉贴墙侧 4 个单位的 inset。
constexpr float DEPTHS[] = {36.0f, 76.0f, 116.0f};
constexpr const char* BANK_FRAMES[] = {"moat/bank-40", "moat/bank-80", "moat/bank-120"};
constexpr const char* LAVA_FRAMES[] = {"moat/lava-40", "moat/lava-80", "moat/lava-120"};
constexpr int SEGMENTS = static_cast<int>(WIDTH / lava_art::EDGE_STEP);
constexpr int ROWS = 6;

int referenceIndex(float depth)
{
    if (depth < (DEPTHS[0] + DEPTHS[1]) * 0.5f) return 0;
    if (depth < (DEPTHS[1] + DEPTHS[2]) * 0.5f) return 1;
    return 2;
}

IconSheet::Entry makeEntry(Layer layer, int index)
{
    const float depth = DEPTHS[index];
    const float centerY = (depth + TOP_ROOM + BOTTOM) * 0.5f;
    IconSheet::Entry entry;
    entry.frame = layer == Layer::Bank ? BANK_FRAMES[index] : LAVA_FRAMES[index];
    entry.halfX = WIDTH * 0.5f + MARGIN;
    entry.half = centerY - BOTTOM + MARGIN;
    entry.pivot = Vec2(-WIDTH * 0.5f, -centerY);
    entry.bake = 1.0f;
    entry.page = IconSheet::PAGE_MOAT;
    entry.draw = [layer, depth, centerY](DrawNode* node, const Color4F&) {
        const Rect band(-WIDTH * 0.5f, -centerY, WIDTH, depth);
        if (layer == Layer::Bank) moat_bank::draw(node, band);
        else lava_art::drawBody(node, band);
    };
    return entry;
}

float floorHeight(float depth)
{
    return std::min(2.0f, depth * 0.05f);
}

std::array<float, ROWS> sampleRows(float depth, float x, float bottom, float top)
{
    return {bottom, 0.0f, floorHeight(depth), lava_art::flowHeight(depth),
            lava_art::edgeHeight(x, depth), top};
}

void fitPreview(Sprite* sprite, const IconSheet::Entry& entry, const Size& size, float reference)
{
    // 只变形已有贴图。控制行固定河床底、近墙暗边和岸线，将河面的宽度变化留在中间。
    // 河岸上方仍按原稿的 sizeFactor 缩放，窄预览也能看到完整的焦土带。
    const float imageHeight = static_cast<float>(IconSheet::cellHeight(entry));
    const float bottom = -entry.pivot.y - imageHeight * 0.5f;
    const float top = bottom + imageHeight;
    const float yScale = moat_bank::sizeFactor(size.height) / moat_bank::sizeFactor(reference);
    const auto rect = sprite->getSpriteFrame()->getRectInPixels();
    const auto* texture = sprite->getTexture();
    const float textureWidth = static_cast<float>(texture->getPixelsWide());
    const float textureHeight = static_cast<float>(texture->getPixelsHigh());
    std::array<V3F_C4B_T2F, (SEGMENTS + 1) * ROWS> vertices;
    std::array<unsigned short, SEGMENTS * (ROWS - 1) * 6> indices;
    for (int column = 0; column <= SEGMENTS; ++column)
    {
        const float t = static_cast<float>(column) / SEGMENTS;
        const float sourceX = WIDTH * t;
        const float targetX = size.width * t;
        const auto source = sampleRows(reference, sourceX, bottom, top);
        const float edge = lava_art::edgeHeight(targetX, size.height);
        const auto target = sampleRows(size.height, targetX, bottom, edge + (top - source[ROWS - 2]) * yScale);
        const float u = (sourceX + MARGIN) / (WIDTH + 2.0f * MARGIN);
        for (int row = 0; row < ROWS; ++row)
        {
            const float v = (source[row] - bottom) / imageHeight;
            vertices[column * ROWS + row] = {
                Vec3(targetX, target[row] - bottom, 0),
                Color4B::WHITE,
                Tex2F((rect.origin.x + rect.size.width * u) / textureWidth,
                      (rect.origin.y + rect.size.height * (1.0f - v)) / textureHeight)};
        }
    }

    std::size_t index = 0;
    for (int column = 0; column < SEGMENTS; ++column)
    {
        for (int row = 0; row + 1 < ROWS; ++row)
        {
            const auto lowerLeft = static_cast<unsigned short>(column * ROWS + row);
            const auto lowerRight = static_cast<unsigned short>(lowerLeft + ROWS);
            indices[index++] = lowerLeft;
            indices[index++] = lowerRight;
            indices[index++] = lowerLeft + 1;
            indices[index++] = lowerRight;
            indices[index++] = lowerRight + 1;
            indices[index++] = lowerLeft + 1;
        }
    }

    PolygonInfo mesh;
    mesh.setTriangles({vertices.data(), indices.data(), static_cast<unsigned>(vertices.size()),
                       static_cast<unsigned>(indices.size())});
    sprite->setPolygonInfo(mesh);
    sprite->setContentSize(Size(size.width, size.height + TOP_ROOM - bottom));
    sprite->setAnchorPoint(Vec2(0, -bottom / sprite->getContentSize().height));
}
}  // namespace

std::vector<IconSheet::Entry> sheetEntries()
{
    std::vector<IconSheet::Entry> result;
    for (int index = 0; index < static_cast<int>(std::size(DEPTHS)); ++index)
    {
        result.push_back(makeEntry(Layer::Bank, index));
        result.push_back(makeEntry(Layer::Lava, index));
    }
    return result;
}

void place(Sprite* sprite, Layer layer, const Rect& band)
{
    sprite->setVisible(false);
    if (band.size.width <= 0 || band.size.height <= 0 || !IconSheet::load(IconSheet::PAGE_MOAT)) return;
    const int index = referenceIndex(band.size.height);
    const char* name = layer == Layer::Bank ? BANK_FRAMES[index] : LAVA_FRAMES[index];
    auto* frame = SpriteFrameCache::getInstance()->getSpriteFrameByName(name);
    if (!frame) return;
    const auto& entry = *IconSheet::find(name);
    // Reuse the sprite after an arbitrary-width preview. Stock widths use a single quad.
    sprite->setBatchNode(nullptr);
    sprite->setSpriteFrame(frame);
    sprite->setPosition(band.origin);
    if (std::abs(band.size.width - WIDTH) < 0.001f && std::abs(band.size.height - DEPTHS[index]) < 0.001f)
    {
        const auto size = sprite->getContentSize();
        sprite->setAnchorPoint(Vec2(0.5f + entry.pivot.x / size.width, 0.5f + entry.pivot.y / size.height));
    }
    else
    {
        fitPreview(sprite, entry, band.size, DEPTHS[index]);
    }
    sprite->setVisible(true);
}
}

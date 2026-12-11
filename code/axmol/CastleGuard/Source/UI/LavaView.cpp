#include "UI/LavaView.h"

#include "Scene/LavaArt.h"
#include "UI/FlameView.h"
#include "UI/IconView.h"

#include <algorithm>
#include <cmath>

using namespace ax;

namespace
{
constexpr uint32_t FLOW_SEED = 7;
// 外沿暖光的颜色（着色圆盘）与每朵的横向间距。
const Color4F GLOW_TINT(1.00f, 0.45f, 0.10f, 1.0f);
constexpr float GLOW_SPACING = 150.0f;
constexpr float SCORCH_HEIGHT = 26.0f;

uint8_t opacityByte(float alpha)
{
    return static_cast<uint8_t>(std::clamp(alpha, 0.0f, 1.0f) * 255.0f + 0.5f);
}

// 摆放用的小随机数：只决定岸石和火舌的位置，种子固定，每次重建结果一样。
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

// 外沿的焦土：岸线以外一段渐隐的暗褐色，把熔岩带和荒野地面接在一起。
void drawScorch(DrawNode* node, float width, float height)
{
    const Color4F inner(0.10f, 0.06f, 0.04f, 0.60f);
    const Color4F outer(0.10f, 0.06f, 0.04f, 0.0f);
    const Vec2 corners[4] = {Vec2(0, height), Vec2(width, height), Vec2(width, height + SCORCH_HEIGHT),
                             Vec2(0, height + SCORCH_HEIGHT)};
    const Color4F colors[4] = {inner, inner, outer, outer};
    const Vec2 first[3] = {corners[0], corners[1], corners[2]};
    const Color4F firstColors[3] = {colors[0], colors[1], colors[2]};
    const Vec2 second[3] = {corners[0], corners[2], corners[3]};
    const Color4F secondColors[3] = {colors[0], colors[2], colors[3]};
    node->drawColoredTriangle(first, firstColors);
    node->drawColoredTriangle(second, secondColors);
}
}  // namespace

LavaView* LavaView::create()
{
    auto* view = new LavaView();
    if (view->init())
    {
        view->autorelease();
        return view;
    }
    delete view;
    return nullptr;
}

bool LavaView::init()
{
    if (!Node::init()) return false;
    // 层次决定绘制顺序，也决定合批：同一张图集页的层相邻，贴图切换最少。
    _body = DrawNode::create();
    addChild(_body, 0);
    _surface = Node::create();
    addChild(_surface, 1);
    _bank = Node::create();
    addChild(_bank, 2);
    _flames = Node::create();
    addChild(_flames, 3);
    _glow = Node::create();
    addChild(_glow, 4);
    _embers = Node::create();
    addChild(_embers, 5);
    setVisible(false);
    scheduleUpdate();
    return true;
}

void LavaView::setBand(const Rect& band)
{
    const float width = band.size.width;
    const float height = band.size.height;
    if (width <= 0.0f || height <= 0.0f)
    {
        if (_flow.width() > 0.0f) rebuild(0.0f, 0.0f);
        setVisible(false);
        return;
    }
    setPosition(band.origin);
    if (std::abs(width - _flow.width()) > 0.5f || std::abs(height - _flow.height()) > 0.5f) rebuild(width, height);
    setVisible(true);
}

void LavaView::rebuild(float width, float height)
{
    _body->clear();
    for (auto* layer : {_surface, _bank, _flames, _glow, _embers}) layer->removeAllChildren();
    _strandViews.clear();
    _crustViews.clear();
    _bubbleViews.clear();
    _emberViews.clear();
    _glowViews.clear();
    _flow.reset(width, height, FLOW_SEED);
    if (width <= 0.0f || height <= 0.0f) return;

    lava_art::drawBody(_body, width, height);
    drawScorch(_body, width, height);

    const auto addView = [](Node* parent, std::vector<IconView*>& pool, const char* frame) {
        auto* view = IconView::create();
        view->show(frame);
        parent->addChild(view);
        pool.push_back(view);
        return view;
    };
    for (const auto& strand : _flow.strands()) addView(_surface, _strandViews, lava_art::FRAME_FLOW[strand.variant]);
    for (const auto& crust : _flow.crusts()) addView(_surface, _crustViews, lava_art::FRAME_CRUST[crust.variant]);
    for (size_t i = 0; i < _flow.bubbles().size(); ++i) addView(_surface, _bubbleViews, lava_art::FRAME_BUBBLE);
    for (size_t i = 0; i < _flow.embers().size(); ++i) addView(_embers, _emberViews, lava_art::FRAME_EMBER);

    const float factor = _flow.sizeFactor();
    Scatter scatter{0x9e3779b9u};

    // 岸石：沿外沿一路排开，两端各竖着排一列。
    const auto placeRock = [&](float x, float y) {
        auto* rock = IconView::create();
        rock->show(lava_art::FRAME_ROCK[static_cast<int>(scatter.next() * 3.0f) % 3]);
        rock->setPosition(Vec2(x, y));
        rock->setScale((0.8f + 0.5f * scatter.next()) * factor);
        if (scatter.next() < 0.5f) rock->setScaleX(-rock->getScaleX());
        _bank->addChild(rock);
    };
    for (float x = -6.0f; x < width + 6.0f; x += 40.0f + 16.0f * scatter.next())
        placeRock(x, height + 1.0f + 3.0f * scatter.next());
    for (float y = 10.0f; y < height - 4.0f; y += 36.0f)
    {
        placeRock(-2.0f, y);
        placeRock(width + 2.0f, y);
    }

    // 外沿的火舌：和城墙火盆同一种火焰，更小，疏疏落落地从岸边窜起。
    const int flames = std::max(2, static_cast<int>(width / 100.0f));
    for (int i = 0; i < flames; ++i)
    {
        auto* flame = FlameView::create(lava_art::FRAME_FLAME);
        flame->setFlameScale((0.65f + 0.5f * scatter.next()) * factor);
        flame->setPosition(Vec2((static_cast<float>(i) + 0.5f) * width / static_cast<float>(flames) + (scatter.next() - 0.5f) * 40.0f,
                                height + 1.0f + 2.0f * scatter.next()));
        _flames->addChild(flame);
    }

    // 外沿的暖光：压在岸线上的几团橙色柔光，亮度在 update 里轻轻起伏。
    const int glows = std::max(1, static_cast<int>(std::ceil(width / GLOW_SPACING)));
    for (int i = 0; i < glows; ++i)
    {
        auto* glow = IconView::create();
        glow->show(lava_art::FRAME_GLOW, 0.0f, GLOW_TINT);
        glow->setPosition(Vec2((static_cast<float>(i) + 0.5f) * width / static_cast<float>(glows), height + 6.0f));
        glow->setScale(width / static_cast<float>(glows) / lava_art::GLOW_REFERENCE * 0.62f, 0.55f * factor);
        _glow->addChild(glow);
        _glowViews.push_back(glow);
    }
    apply();
}

bool LavaView::shownInHierarchy() const
{
    for (const Node* node = this; node; node = node->getParent())
        if (!node->isVisible()) return false;
    return true;
}

void LavaView::update(float dt)
{
    if (_flow.width() <= 0.0f || !shownInHierarchy()) return;
    _time += dt;
    _flow.step(dt);
    apply();
}

void LavaView::apply()
{
    const auto& strands = _flow.strands();
    for (size_t i = 0; i < strands.size() && i < _strandViews.size(); ++i)
    {
        const auto& strand = strands[i];
        auto* view = _strandViews[i];
        const float fade = _flow.edgeFade(strand.x);
        view->setVisible(fade > 0.01f);
        view->setPosition(Vec2(strand.x, strand.y));
        view->setScaleX(strand.length);
        view->setOpacity(opacityByte(0.9f * fade));
    }

    const auto& crusts = _flow.crusts();
    for (size_t i = 0; i < crusts.size() && i < _crustViews.size(); ++i)
    {
        const auto& crust = crusts[i];
        auto* view = _crustViews[i];
        const float fade = _flow.edgeFade(crust.x);
        view->setVisible(fade > 0.01f);
        view->setPosition(Vec2(crust.x, crust.y));
        view->setScale(crust.scale);
        view->setRotation(crust.tilt);
        view->setOpacity(opacityByte(fade));
    }

    const auto& bubbles = _flow.bubbles();
    for (size_t i = 0; i < bubbles.size() && i < _bubbleViews.size(); ++i)
    {
        const auto& bubble = bubbles[i];
        auto* view = _bubbleViews[i];
        if (bubble.stage == lava_flow::BubbleStage::Waiting)
        {
            view->setVisible(false);
            continue;
        }
        const float t = std::clamp(bubble.progress(), 0.0f, 1.0f);
        view->setPosition(Vec2(bubble.x, bubble.y));
        if (bubble.stage == lava_flow::BubbleStage::Growing)
        {
            // 先快后慢地鼓起来，临破前再胀一下。
            const float swell = 1.0f + 0.15f * std::clamp((t - 0.85f) / 0.15f, 0.0f, 1.0f);
            view->show(lava_art::FRAME_BUBBLE);
            view->setScale(bubble.size * (0.25f + 0.75f * (1.0f - (1.0f - t) * (1.0f - t))) * swell);
            view->setOpacity(255);
        }
        else
        {
            view->show(lava_art::FRAME_POP);
            view->setScale(bubble.size * (0.7f + 0.9f * t));
            view->setOpacity(opacityByte(1.0f - t));
        }
    }

    const auto& embers = _flow.embers();
    for (size_t i = 0; i < embers.size() && i < _emberViews.size(); ++i)
    {
        const auto& ember = embers[i];
        auto* view = _emberViews[i];
        view->setVisible(ember.alive);
        if (!ember.alive) continue;
        const float life = ember.life01();
        view->setPosition(Vec2(ember.x, ember.y));
        view->setScale(ember.size * (1.0f - 0.5f * life));
        view->setOpacity(opacityByte(std::pow(1.0f - life, 0.7f)));
    }

    for (size_t i = 0; i < _glowViews.size(); ++i)
    {
        const float phase = static_cast<float>(i) * 1.3f;
        _glowViews[i]->setOpacity(opacityByte(0.42f + 0.12f * std::sin(_time * 2.0f + phase) + 0.05f * std::sin(_time * 5.3f + phase)));
    }
}

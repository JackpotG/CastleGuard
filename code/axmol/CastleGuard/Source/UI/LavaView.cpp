#include "UI/LavaView.h"

#include "Scene/GroundDepth.h"
#include "Scene/LavaArt.h"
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
constexpr float SPILL_DROP = 4.0f;      // 洒在城墙顶上的暖光，中心比带的下沿再低多少
constexpr float FLATTEN_CRUST = 0.62f;  // 浮渣压扁成贴着岩浆面的样子（斜俯视下，水平面上的东西纵向被压短）
constexpr float FLATTEN_BUBBLE = 0.82f;
constexpr float FLATTEN_POP = 0.50f;    // 破裂的圆环在水平面上，斜着看是扁椭圆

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
    if (std::abs(width - _flow.width()) > 0.5f || std::abs(height - _bandHeight) > 0.5f) rebuild(width, height);
    setVisible(true);
}

void LavaView::rebuild(float width, float height)
{
    _body->clear();
    for (auto* layer : {_surface, _bank, _glow, _embers}) layer->removeAllChildren();
    _strandViews.clear();
    _crustViews.clear();
    _bubbleViews.clear();
    _emberViews.clear();
    _glowViews.clear();
    _spillViews.clear();
    _bandHeight = height;
    // 动画只在熔岩面上：前沿凹得最深处以下，元素不会跑到熔岩之外。
    const float surface = lava_art::flowHeight(height);
    _flow.reset(width, surface, FLOW_SEED);
    if (width <= 0.0f || surface <= 0.0f) return;

    lava_art::drawBody(_body, width, height);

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

    // 冷却的碎岩：稀疏地散落在前沿外的地面上，很小，和地面上的石头一样平躺着。熔岩带两端伸到屏幕之外，所以没有端头。
    const auto placeRock = [&](float x, float y) {
        auto* rock = IconView::create();
        rock->show(lava_art::FRAME_ROCK[static_cast<int>(scatter.next() * 3.0f) % 3]);
        rock->setPosition(Vec2(x, y));
        rock->setScale((0.40f + 0.30f * scatter.next()) * factor);
        if (scatter.next() < 0.5f) rock->setScaleX(-rock->getScaleX());
        _bank->addChild(rock);
    };
    for (float x = 20.0f; x < width - 20.0f; x += 130.0f + 70.0f * scatter.next())
        placeRock(x, lava_art::edgeHeight(x, height) + 7.0f + 9.0f * scatter.next());

    // 暖光：岸壁脚下一排橙色柔光照亮岸壁，近墙一侧再洒一排盖到城墙顶的墙垛上，亮度在 update 里轻轻起伏。
    const int glows = std::max(1, static_cast<int>(std::ceil(width / GLOW_SPACING)));
    for (int i = 0; i < glows; ++i)
    {
        const float x = (static_cast<float>(i) + 0.5f) * width / static_cast<float>(glows);
        const float scaleX = width / static_cast<float>(glows) / lava_art::GLOW_REFERENCE * 0.62f;
        auto* glow = IconView::create();
        glow->show(lava_art::FRAME_GLOW, 0.0f, GLOW_TINT);
        glow->setPosition(Vec2(x, lava_art::edgeHeight(x, height)));
        glow->setScale(scaleX, 0.55f * factor);
        _glow->addChild(glow);
        _glowViews.push_back(glow);

        auto* spill = IconView::create();
        spill->show(lava_art::FRAME_GLOW, 0.0f, GLOW_TINT);
        spill->setPosition(Vec2(x, -SPILL_DROP));
        spill->setScale(scaleX * 1.15f, 0.62f * factor);
        _glow->addChild(spill);
        _spillViews.push_back(spill);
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
    // 近大远小：y 是离城墙的距离，0 是近墙一侧，surface 是远岸脚下。
    const float surface = std::max(_flow.height(), 1.0f);
    const auto depthAt = [surface](float y) { return ground_depth::bandScale(y / surface); };

    const auto& strands = _flow.strands();
    for (size_t i = 0; i < strands.size() && i < _strandViews.size(); ++i)
    {
        const auto& strand = strands[i];
        auto* view = _strandViews[i];
        const float fade = _flow.edgeFade(strand.x);
        view->setVisible(fade > 0.01f);
        const float depth = depthAt(strand.y);
        view->setPosition(Vec2(strand.x, strand.y));
        view->setScale(strand.length * depth, depth);
        view->setOpacity(opacityByte(0.9f * fade));
    }

    const auto& crusts = _flow.crusts();
    for (size_t i = 0; i < crusts.size() && i < _crustViews.size(); ++i)
    {
        const auto& crust = crusts[i];
        auto* view = _crustViews[i];
        const float fade = _flow.edgeFade(crust.x);
        view->setVisible(fade > 0.01f);
        const float size = crust.scale * depthAt(crust.y);
        view->setPosition(Vec2(crust.x, crust.y));
        view->setScale(size, size * FLATTEN_CRUST);
        view->setRotation(crust.tilt * 0.35f);  // 压扁之后再大幅旋转会歪斜，倾角只留一点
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
        const float depth = depthAt(bubble.y);
        view->setPosition(Vec2(bubble.x, bubble.y));
        if (bubble.stage == lava_flow::BubbleStage::Growing)
        {
            // 先快后慢地鼓起来，临破前再胀一下。
            const float swell = 1.0f + 0.15f * std::clamp((t - 0.85f) / 0.15f, 0.0f, 1.0f);
            view->show(lava_art::FRAME_BUBBLE);
            const float size = bubble.size * depth * (0.25f + 0.75f * (1.0f - (1.0f - t) * (1.0f - t))) * swell;
            view->setScale(size, size * FLATTEN_BUBBLE);
            view->setOpacity(255);
        }
        else
        {
            view->show(lava_art::FRAME_POP);
            const float size = bubble.size * depth * (0.7f + 0.9f * t);
            view->setScale(size, size * FLATTEN_POP);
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
        const float level = 0.42f + 0.12f * std::sin(_time * 2.0f + phase) + 0.05f * std::sin(_time * 5.3f + phase);
        _glowViews[i]->setOpacity(opacityByte(level));
        if (i < _spillViews.size()) _spillViews[i]->setOpacity(opacityByte(level * 0.95f));
    }
}

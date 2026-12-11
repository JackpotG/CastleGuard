#include "UI/CastleWallView.h"

#include "Scene/CastleWorldLayout.h"

#include <algorithm>
#include <string>

using namespace ax;

CastleWallView* CastleWallView::create()
{
    auto* view = new CastleWallView();
    if (view->init())
    {
        view->autorelease();
        return view;
    }
    delete view;
    return nullptr;
}

bool CastleWallView::init()
{
    if (!Node::init())
        return false;
    _art = DrawNode::create();
    addChild(_art, 0);
    _plaque = ui::Text::create("1", "Arial", 24);
    _plaque->setTextColor(Color4B(243, 226, 165, 255));
    addChild(_plaque, 1);
    return true;
}

void CastleWallView::setPlaque(const std::string& text)
{
    if (text == _plaqueText)
        return;
    _plaqueText = text;
    _plaque->setString(text);
    // 铭牌宽约 64：按字符数缩小字号，一到两个字保持 24。
    const auto glyphs = std::count_if(text.begin(), text.end(), [](unsigned char c) { return (c & 0xC0) != 0x80; });
    _plaque->setFontSize(std::min(24.0f, 70.0f / static_cast<float>(std::max<std::ptrdiff_t>(1, glyphs))));
}

// 以“城内坐标”绘制整座城墙：墙脚在 cityWallBase，墙顶平台接到战场。节点本身要放在 -cityPanDistance 处，
// 这样平台正好落在战场底部，也和主城面板里城内的地面严丝合缝。
void CastleWallView::layout(const Vec2& origin, const Size& visibleSize)
{
    const float left = origin.x;
    const float bottom = origin.y;
    const float w = visibleSize.width;
    const float h = visibleSize.height;
    const float cityTop = bottom + h;
    const float right = left + w;
    const float centerX = left + w * 0.5f;
    const float wallBase = bottom + castle_world_layout::cityWallBase(visibleSize);

    _art->clear();
    // 墙顶平面接到战场；面向城内的门墙用深一层的立面表达高度。
    const float wallFaceTop = cityTop - castle_world_layout::platformDepth(visibleSize);
    _art->drawSolidRect(Vec2(left, wallBase), Vec2(right, wallFaceTop),
                            Color4F(0.41f, 0.44f, 0.48f, 1.0f));
    _art->drawSolidRect(Vec2(left, wallFaceTop), Vec2(right, cityTop),
                            Color4F(0.50f, 0.50f, 0.55f, 1.0f));
    _art->drawSolidRect(Vec2(left, wallBase), Vec2(right, wallBase + h * 0.014f),
                            Color4F(0.32f, 0.37f, 0.39f, 1.0f));
    for (float x = left + w * 0.04f; x < right; x += w * 0.12f)
        _art->drawLine(Vec2(x, wallBase + h * 0.018f),
                           Vec2(x, wallFaceTop - h * 0.006f),
                           Color4F(0.39f, 0.41f, 0.45f, 0.62f), 2.0f);
    _art->drawLine(Vec2(left, wallFaceTop), Vec2(right, wallFaceTop),
                       Color4F(0.25f, 0.30f, 0.33f, 1.0f), 3.0f);
    _art->drawLine(Vec2(left, wallFaceTop + h * 0.032f),
                       Vec2(right, wallFaceTop + h * 0.032f),
                       Color4F(0.65f, 0.65f, 0.67f, 0.60f), 2.0f);
    for (bool rightSide : {false, true})
    {
        const Rect deck = castle_world_layout::cornerTowerDeck(Rect(origin, visibleSize), cityTop, rightSide);
        const Vec2 towerFoot(deck.getMinX(), wallBase - h * 0.025f);
        const Vec2 towerTop(deck.getMaxX(), deck.getMaxY());
        _art->drawSolidRect(towerFoot, Vec2(deck.getMaxX(), deck.getMinY()),
                                Color4F(0.39f, 0.44f, 0.47f, 1.0f));
        _art->drawSolidRect(deck.origin, towerTop,
                                Color4F(0.57f, 0.59f, 0.60f, 1.0f));
        _art->drawRect(towerFoot, towerTop, Color4F(0.24f, 0.31f, 0.35f, 1.0f), 3.0f);
    }
    const float gateHalfW = w * 0.085f;
    const Vec2 gate[] = {
        Vec2(centerX - gateHalfW, wallBase), Vec2(centerX + gateHalfW, wallBase),
        Vec2(centerX + gateHalfW, wallFaceTop - h * 0.018f),
        Vec2(centerX + gateHalfW * 0.70f, wallFaceTop),
        Vec2(centerX - gateHalfW * 0.70f, wallFaceTop),
        Vec2(centerX - gateHalfW, wallFaceTop - h * 0.018f),
    };
    _art->drawSolidPoly(gate, 6, Color4F(0.23f, 0.27f, 0.28f, 1.0f));
    _art->drawSolidRect(Vec2(centerX - gateHalfW * 0.8f, wallBase + h * 0.010f),
                            Vec2(centerX + gateHalfW * 0.8f, wallBase + h * 0.043f),
                            Color4F(0.47f, 0.35f, 0.25f, 1.0f));
    _art->drawLine(Vec2(centerX, wallBase + h * 0.010f),
                       Vec2(centerX, wallBase + h * 0.043f),
                       Color4F(0.80f, 0.69f, 0.46f, 1.0f), 2.0f);
    const Vec2 stageCenter(centerX - w * 0.14f, wallBase + h * 0.030f);
    const float plaqueHalfW = std::min(w * 0.043f, 32.0f);
    const float plaqueHalfH = std::min(h * 0.016f, 20.0f);
    _art->drawSolidRect(stageCenter - Vec2(plaqueHalfW, plaqueHalfH),
                            stageCenter + Vec2(plaqueHalfW, plaqueHalfH),
                            Color4F(0.24f, 0.30f, 0.32f, 1.0f));
    _art->drawRect(stageCenter - Vec2(plaqueHalfW, plaqueHalfH),
                       stageCenter + Vec2(plaqueHalfW, plaqueHalfH),
                       Color4F(0.77f, 0.69f, 0.48f, 1.0f), 2.5f);
    for (float dx : {-plaqueHalfW + 7.0f, plaqueHalfW - 7.0f})
        _art->drawSolidCircle(stageCenter + Vec2(dx, 0.0f), 2.0f, 0.0f, 12,
                                  Color4F(0.77f, 0.69f, 0.48f, 1.0f));
    _plaque->setPosition(stageCenter);
    const float parapetY = wallFaceTop -
                            h * castle_world_layout::INNER_PARAPET_RATIO;
    const float merlonW = w * 0.040f;
    for (float x = left; x + merlonW <= right; x += merlonW * 1.7f)
        _art->drawSolidRect(Vec2(x, parapetY),
                                Vec2(x + merlonW, wallFaceTop + h * 0.013f),
                                Color4F(0.66f, 0.68f, 0.69f, 1.0f));
    _art->drawSolidRect(Vec2(centerX - w * 0.16f, wallFaceTop - h * 0.028f),
                            Vec2(centerX + w * 0.16f, wallFaceTop + h * 0.017f),
                            Color4F(0.34f, 0.39f, 0.42f, 1.0f));
    _art->drawSolidRect(Vec2(centerX - w * 0.16f, wallFaceTop + h * 0.003f),
                            Vec2(centerX + w * 0.16f, wallFaceTop + h * 0.017f),
                            Color4F(0.70f, 0.72f, 0.72f, 1.0f));
    for (float x = centerX - w * 0.15f; x < centerX + w * 0.15f; x += merlonW * 1.5f)
        _art->drawSolidRect(Vec2(x, wallFaceTop - h * 0.028f),
                                Vec2(x + merlonW, wallFaceTop - h * 0.007f),
                                Color4F(0.61f, 0.64f, 0.66f, 1.0f));
    const float outerMerlonW = 22.0f;
    const float outerMerlonH = 14.0f;
    const float outerMerlonGap = 14.0f;
    for (float x = left; x + outerMerlonW <= right;
         x += outerMerlonW + outerMerlonGap)
        _art->drawSolidRect(Vec2(x, cityTop),
                                Vec2(x + outerMerlonW, cityTop + outerMerlonH),
                                Color4F(0.62f, 0.62f, 0.67f, 1.0f));

}

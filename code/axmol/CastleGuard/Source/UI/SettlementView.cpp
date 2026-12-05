#include "UI/SettlementView.h"

#include <algorithm>

using namespace ax;

namespace
{
constexpr float SETTLEMENT_BUTTON_W = 170.0f;
constexpr float SETTLEMENT_BUTTON_H = 68.0f;
constexpr float SETTLEMENT_BUTTON_GAP = 18.0f;
}

void SettlementView::init(Scene* scene)
{
    _layer = Node::create();
    _layer->setVisible(false);
    scene->addChild(_layer, 20);

    _backdrop = DrawNode::create();
    _layer->addChild(_backdrop, 0);
    _panel = DrawNode::create();
    _layer->addChild(_panel, 1);
    _art = DrawNode::create();
    _layer->addChild(_art, 2);
    constexpr const char* captions[] = {"击杀", "金币", "水晶"};
    for (size_t i = 0; i < _values.size(); ++i)
    {
        _captions[i] = Label::createWithSystemFont(captions[i], "Arial", 24);
        _captions[i]->setTextColor(Color4B(205, 215, 230, 255));
        _layer->addChild(_captions[i], 3);
        _values[i] = Label::createWithSystemFont("", "Arial", 32);
        _values[i]->setTextColor(Color4B(250, 248, 232, 255));
        _layer->addChild(_values[i], 3);
    }

    _title = Label::createWithSystemFont("", "Arial", 48);
    _layer->addChild(_title, 2);
    _rewards = Label::createWithSystemFont("", "Arial", 30);
    _rewards->setAlignment(TextHAlignment::CENTER);
    _layer->addChild(_rewards, 2);
    _totals = Label::createWithSystemFont("", "Arial", 25);
    _totals->setTextColor(Color4B(205, 215, 230, 255));
    _layer->addChild(_totals, 2);

    _restartButton = Node::create();
    auto restartBg = DrawNode::create();
    restartBg->drawSolidRect(Vec2::ZERO, Vec2(SETTLEMENT_BUTTON_W, SETTLEMENT_BUTTON_H),
                             Color4F(0.18f, 0.58f, 0.36f, 1.0f));
    restartBg->drawRect(Vec2::ZERO, Vec2(SETTLEMENT_BUTTON_W, SETTLEMENT_BUTTON_H),
                        Color4F(0.75f, 1.0f, 0.84f, 1.0f), 3.0f);
    restartBg->drawCircle(Vec2(30.0f, 34.0f), 14.0f, 0.0f, 22, false,
                          Color4F(0.91f, 1.0f, 0.91f, 1.0f), 3.0f);
    restartBg->drawSolidTriangle(Vec2(14.0f, 44.0f), Vec2(29.0f, 42.0f),
                                  Vec2(20.0f, 31.0f), Color4F::WHITE, Color4F::WHITE);
    _restartButton->addChild(restartBg);
    _restartLabel = Label::createWithSystemFont("再来一局", "Arial", 30);
    _restartLabel->setPosition(Vec2(108.0f, SETTLEMENT_BUTTON_H * 0.5f));
    _restartButton->addChild(_restartLabel, 1);
    _layer->addChild(_restartButton, 2);


    _nextButton = Node::create();
    auto nextBg = DrawNode::create();
    nextBg->drawSolidRect(Vec2::ZERO, Vec2(SETTLEMENT_BUTTON_W, SETTLEMENT_BUTTON_H),
                          Color4F(0.18f, 0.48f, 0.55f, 1.0f));
    nextBg->drawRect(Vec2::ZERO, Vec2(SETTLEMENT_BUTTON_W, SETTLEMENT_BUTTON_H),
                     Color4F(0.64f, 0.91f, 0.94f, 1.0f), 3.0f);
    nextBg->drawLine(Vec2(18.0f, 34.0f), Vec2(48.0f, 34.0f), Color4F::WHITE, 4.0f);
    nextBg->drawSolidTriangle(Vec2(49.0f, 34.0f), Vec2(34.0f, 45.0f),
                               Vec2(34.0f, 23.0f), Color4F::WHITE, Color4F::WHITE);
    _nextButton->addChild(nextBg);
    _nextLabel = Label::createWithSystemFont("下一关", "Arial", 26);
    _nextLabel->setPosition(Vec2(108.0f, SETTLEMENT_BUTTON_H * 0.5f));
    _nextButton->addChild(_nextLabel, 1);
    _layer->addChild(_nextButton, 2);

    _homeButton = Node::create();
    auto modeBg = DrawNode::create();
    modeBg->drawSolidRect(Vec2::ZERO, Vec2(SETTLEMENT_BUTTON_W, SETTLEMENT_BUTTON_H),
                          Color4F(0.40f, 0.30f, 0.58f, 1.0f));
    modeBg->drawRect(Vec2::ZERO, Vec2(SETTLEMENT_BUTTON_W, SETTLEMENT_BUTTON_H),
                     Color4F(0.88f, 0.82f, 1.0f, 1.0f), 3.0f);
    modeBg->drawSolidTriangle(Vec2(15.0f, 36.0f), Vec2(50.0f, 36.0f),
                              Vec2(32.0f, 50.0f), Color4F::WHITE, Color4F::WHITE);
    modeBg->drawSolidRect(Vec2(20.0f, 19.0f), Vec2(44.0f, 36.0f), Color4F::WHITE);
    modeBg->drawSolidRect(Vec2(29.0f, 19.0f), Vec2(36.0f, 32.0f),
                           Color4F(0.40f, 0.30f, 0.58f, 1.0f));
    _homeButton->addChild(modeBg);
    _homeLabel = Label::createWithSystemFont("王城", "Arial", 28);
    _homeLabel->setPosition(Vec2(108.0f, SETTLEMENT_BUTTON_H * 0.5f));
    _homeButton->addChild(_homeLabel, 1);
    _layer->addChild(_homeButton, 2);

}

void SettlementView::layout(const Vec2& origin, const Size& visibleSize)
{
    const float right = origin.x + visibleSize.width;
    const float top = origin.y + visibleSize.height;
    const bool campaign = _mode == Mode::Campaign;
    const float panelW = std::min(campaign ? 600.0f : 560.0f,
                                  visibleSize.width * 0.90f);
    const bool showLoot = campaign && !_totals->getString().empty();
    const float panelH = std::min(campaign ? (showLoot ? 415.0f : 360.0f) : 520.0f,
                                  visibleSize.height * 0.76f);
    const Vec2 center(origin.x + visibleSize.width * 0.5f, origin.y + visibleSize.height * 0.5f);
    const Vec2 panelMin(center.x - panelW * 0.5f, center.y - panelH * 0.5f);
    const Vec2 panelMax(center.x + panelW * 0.5f, center.y + panelH * 0.5f);

    _backdrop->clear();
    _backdrop->drawSolidRect(origin, Vec2(right, top), Color4F(0.02f, 0.03f, 0.05f, 0.78f));
    _panel->clear();
    _panel->drawSolidRect(panelMin, panelMax, Color4F(0.10f, 0.12f, 0.17f, 0.98f));
    _panel->drawRect(panelMin, panelMax, Color4F(0.68f, 0.74f, 0.84f, 1.0f), 3.0f);

    _title->setPosition(Vec2(center.x, center.y + panelH * 0.34f));
    _rewards->setVisible(!campaign);
    _rewards->setPosition(Vec2(center.x, center.y + panelH * 0.10f));
    _totals->setPosition(Vec2(center.x, center.y - panelH * (campaign ? 0.20f : 0.18f)));
    _art->clear();
    _art->setVisible(campaign);
    for (size_t i = 0; i < _values.size(); ++i)
    {
        _captions[i]->setVisible(campaign);
        _values[i]->setVisible(campaign);
    }

    if (campaign)
    {
        const float iconY = center.y + panelH * 0.145f;
        const float spacing = std::min(165.0f, panelW * 0.28f);
        const Vec2 target(center.x - spacing, iconY);
        const Vec2 coin(center.x, iconY);
        const Vec2 crystal(center.x + spacing, iconY);
        const Color4F crosshair(1.0f, 0.65f, 0.55f, 1.0f);
        _art->drawCircle(target, 20.0f, 0.0f, 32, false, crosshair, 3.5f);
        const Vec2 directions[] = {Vec2(1, 0), Vec2(-1, 0), Vec2(0, 1), Vec2(0, -1)};
        for (const auto& direction : directions)
            _art->drawLine(target + direction * 13.0f, target + direction * 27.0f, crosshair, 3.5f);
        _art->drawSolidCircle(target, 4.0f, 0.0f, 16, crosshair);

        _art->drawSolidCircle(coin, 25.0f, 0.0f, 32, Color4F(0.96f, 0.71f, 0.22f, 1.0f));
        _art->drawCircle(coin, 18.0f, 0.0f, 32, false, Color4F(0.60f, 0.34f, 0.08f, 1.0f), 2.5f);
        _art->drawLine(coin + Vec2(0.0f, -9.0f), coin + Vec2(0.0f, 9.0f),
                       Color4F(1.0f, 0.96f, 0.64f, 1.0f), 5.0f);

        const Vec2 gem[] = {crystal + Vec2(-25.0f, 8.0f), crystal + Vec2(-14.0f, 22.0f),
                            crystal + Vec2(14.0f, 22.0f), crystal + Vec2(25.0f, 8.0f),
                            crystal + Vec2(0.0f, -26.0f)};
        _art->drawSolidPoly(gem, 5, Color4F(0.31f, 0.73f, 0.91f, 1.0f));
        _art->drawSolidPoly(gem, 4, Color4F(0.73f, 0.94f, 1.0f, 1.0f));
        const Color4F facet(0.17f, 0.47f, 0.65f, 1.0f);
        _art->drawLine(crystal + Vec2(-9.0f, 8.0f), gem[4], facet, 2.5f);
        _art->drawLine(crystal + Vec2(9.0f, 8.0f), gem[4], facet, 2.5f);

        const Vec2 iconPositions[] = {target, coin, crystal};
        for (size_t i = 0; i < _values.size(); ++i)
        {
            _captions[i]->setPosition(iconPositions[i] + Vec2(0.0f, -47.0f));
            _values[i]->setPosition(iconPositions[i] + Vec2(0.0f, -83.0f));
        }
    }

    const int buttonCount = 1 + _homeButton->isVisible() + _nextButton->isVisible();
    const float rowW = buttonCount * SETTLEMENT_BUTTON_W + (buttonCount - 1) * SETTLEMENT_BUTTON_GAP;
    const float buttonScale = std::min(1.0f, (panelW - 40.0f) / rowW);
    const float buttonY = panelMin.y + (campaign ? 24.0f : 28.0f);
    float buttonX = center.x - rowW * buttonScale * 0.5f;
    const auto placeButton = [&](Node* button, Rect& hitRect) {
        if (!button->isVisible())
            return;
        button->setScale(buttonScale);
        button->setPosition(Vec2(buttonX, buttonY));
        hitRect = Rect(buttonX, buttonY, SETTLEMENT_BUTTON_W * buttonScale, SETTLEMENT_BUTTON_H * buttonScale);
        buttonX += (SETTLEMENT_BUTTON_W + SETTLEMENT_BUTTON_GAP) * buttonScale;
    };
    placeButton(_homeButton, _homeRect);
    placeButton(_restartButton, _restartRect);
    placeButton(_nextButton, _nextRect);
}

void SettlementView::present(const Presentation& presentation)
{
    _mode = presentation.mode;
    _title->setString(
        _mode == Mode::Core ? (presentation.victory ? "核心玩法验证完成" : "核心玩法验证失败")
        : _mode == Mode::Endless ? "无尽守城结束"
        : presentation.victory ? "守城成功" : "城墙失守");
    _title->setTextColor(presentation.victory ? Color4B(120, 245, 160, 255) : Color4B(255, 125, 105, 255));
    if (_mode == Mode::Core)
    {
        _rewards->setString(
            StringUtils::format("本局击杀  %d\n练习局：不结算金币、水晶或关卡进度", presentation.result.kills));
        _totals->setString(
            StringUtils::format("永久数据未改变：金币 %d    水晶 %d", presentation.totalCoins,
                                presentation.totalCrystals));
    }
    else if (_mode == Mode::Endless)
    {
        _rewards->setString(
            StringUtils::format("守住 %d 波    击杀 %d\n金币 +%d", presentation.completedWaves,
                                presentation.result.kills, presentation.result.coinsEarned));
        _totals->setString(
            StringUtils::format("持有：金币 %d    水晶 %d", presentation.totalCoins,
                                presentation.totalCrystals));
    }
    else
    {
        _rewards->setString("");
        _values[0]->setString(StringUtils::format("%d", presentation.result.kills));
        _values[1]->setString(StringUtils::format("+%d", presentation.result.coinsEarned));
        _values[2]->setString(StringUtils::format("+%d", presentation.result.crystalsEarned));
        _totals->setString(presentation.rewardName.empty()
                                         ? "" : "已领取  " + presentation.rewardName);
    }
    _restartLabel->setString(restartText());
    const bool campaign = _mode == Mode::Campaign;
    _homeButton->setVisible(_mode != Mode::Core);
    _nextButton->setVisible(campaign && presentation.victory && presentation.hasNextStage);
    _homeLabel->setString(campaign ? "王城" : "主页");
    _visible = true;
    _layer->setVisible(true);
}

void SettlementView::hide()
{
    _visible = false;
    _layer->setVisible(false);
}

void SettlementView::blockForPreview()
{
    _visible = true;
    _layer->setVisible(false);
}

const char* SettlementView::restartText() const
{
    return _mode == Mode::Core ? "再次验证" : _mode == Mode::Endless ? "再守一次" : "重试";
}

SettlementView::Action SettlementView::actionAt(const Vec2& point) const
{
    if (!_visible) return Action::None;
    if (_nextButton->isVisible() && _nextRect.containsPoint(point)) return Action::Next;
    if (_restartButton->isVisible() && _restartRect.containsPoint(point)) return Action::Restart;
    if (_homeButton->isVisible() && _homeRect.containsPoint(point)) return Action::Home;
    return Action::None;
}

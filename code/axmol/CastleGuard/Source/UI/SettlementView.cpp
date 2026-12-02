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
    for (auto& value : _values)
    {
        value = Label::createWithSystemFont("", "Arial", 31);
        value->setTextColor(Color4B(244, 245, 224, 255));
        _layer->addChild(value, 3);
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

    _claimButton = Node::create();
    auto claimBg = DrawNode::create();
    claimBg->drawSolidRect(Vec2::ZERO, Vec2(SETTLEMENT_BUTTON_W, SETTLEMENT_BUTTON_H),
                           Color4F(0.54f, 0.39f, 0.17f, 1.0f));
    claimBg->drawRect(Vec2::ZERO, Vec2(SETTLEMENT_BUTTON_W, SETTLEMENT_BUTTON_H),
                      Color4F(1.0f, 0.84f, 0.42f, 1.0f), 3.0f);
    claimBg->drawSolidRect(Vec2(18.0f, 23.0f), Vec2(47.0f, 39.0f),
                           Color4F(0.30f, 0.22f, 0.13f, 1.0f));
    claimBg->drawLine(Vec2(18.0f, 39.0f), Vec2(47.0f, 39.0f),
                      Color4F(1.0f, 0.84f, 0.42f, 1.0f), 3.0f);
    claimBg->drawSolidCircle(Vec2(32.0f, 45.0f), 7.0f, 0.0f, 14,
                             Color4F(1.0f, 0.80f, 0.26f, 1.0f));
    _claimButton->addChild(claimBg);
    auto claimLabel = Label::createWithSystemFont("领取", "Arial", 29);
    claimLabel->setPosition(Vec2(108.0f, SETTLEMENT_BUTTON_H * 0.5f));
    _claimButton->addChild(claimLabel, 1);
    _layer->addChild(_claimButton, 2);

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
    const float panelH = std::min(campaign ? 550.0f : 520.0f,
                                  visibleSize.height * 0.76f);
    const Vec2 center((origin.x + right) * 0.5f, origin.y + visibleSize.height * 0.5f);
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
    _totals->setPosition(Vec2(center.x, center.y - panelH * 0.18f));
    _art->clear();
    _art->setVisible(campaign);
    for (auto* value : _values) value->setVisible(campaign);

    Vec2 claimPos(center.x - SETTLEMENT_BUTTON_W * 0.5f, panelMin.y + 33.0f);
    Vec2 modePos(center.x - SETTLEMENT_BUTTON_W * 0.5f, panelMin.y + 33.0f);
    Vec2 restartPos = modePos;
    Vec2 nextPos = modePos;
    if (campaign)
    {
        const Color4F seal = _victory ? Color4F(0.36f, 0.75f, 0.51f, 1.0f)
                                                : Color4F(0.86f, 0.40f, 0.34f, 1.0f);
        const Vec2 sealCenter(center.x, center.y + panelH * 0.20f);
        _art->drawCircle(sealCenter, 39.0f, 0.0f, 32, false, seal, 5.0f);
        if (_victory)
        {
            _art->drawLine(sealCenter + Vec2(-20.0f, 0.0f),
                                      sealCenter + Vec2(-5.0f, -15.0f), seal, 7.0f);
            _art->drawLine(sealCenter + Vec2(-5.0f, -15.0f),
                                      sealCenter + Vec2(23.0f, 18.0f), seal, 7.0f);
        }
        else
        {
            _art->drawLine(sealCenter + Vec2(-17.0f, -17.0f),
                                      sealCenter + Vec2(17.0f, 17.0f), seal, 6.0f);
            _art->drawLine(sealCenter + Vec2(-17.0f, 17.0f),
                                      sealCenter + Vec2(17.0f, -17.0f), seal, 6.0f);
        }
        const float iconY = center.y + panelH * 0.015f;
        const float spacing = std::min(165.0f, panelW * 0.28f);
        const Vec2 targets[] = {Vec2(center.x - spacing, iconY),
                                Vec2(center.x, iconY), Vec2(center.x + spacing, iconY)};
        _art->drawCircle(targets[0], 22.0f, 0.0f, 24, false,
                                   Color4F(0.84f, 0.51f, 0.45f, 1.0f), 3.0f);
        _art->drawCircle(targets[0], 8.0f, 0.0f, 20, false,
                                   Color4F(0.84f, 0.51f, 0.45f, 1.0f), 3.0f);
        _art->drawSolidCircle(targets[1], 23.0f, 0.0f, 24,
                                        Color4F(0.95f, 0.69f, 0.17f, 1.0f));
        _art->drawCircle(targets[1], 16.0f, 0.0f, 24, false,
                                   Color4F(1.0f, 0.87f, 0.39f, 1.0f), 3.0f);
        const Vec2 gem[] = {targets[2] + Vec2(0.0f, 27.0f),
                            targets[2] + Vec2(21.0f, 4.0f),
                            targets[2] + Vec2(12.0f, -22.0f),
                            targets[2] + Vec2(-12.0f, -22.0f),
                            targets[2] + Vec2(-21.0f, 4.0f)};
        _art->drawSolidPoly(gem, 5, Color4F(0.39f, 0.82f, 0.94f, 1.0f));
        for (size_t i = 0; i < _values.size(); ++i)
            _values[i]->setPosition(targets[i] + Vec2(0.0f, -56.0f));

        const float rowW = SETTLEMENT_BUTTON_W * 3.0f + SETTLEMENT_BUTTON_GAP * 2.0f;
        modePos = Vec2(center.x - rowW * 0.5f, panelMin.y + 33.0f);
        restartPos = modePos + Vec2(SETTLEMENT_BUTTON_W + SETTLEMENT_BUTTON_GAP, 0.0f);
        nextPos = restartPos + Vec2(SETTLEMENT_BUTTON_W + SETTLEMENT_BUTTON_GAP, 0.0f);
        if (!_victory || !_hasNextStage)
        {
            const float pairW = SETTLEMENT_BUTTON_W * 2.0f + SETTLEMENT_BUTTON_GAP;
            modePos = Vec2(center.x - pairW * 0.5f, panelMin.y + 33.0f);
            restartPos = modePos + Vec2(SETTLEMENT_BUTTON_W + SETTLEMENT_BUTTON_GAP, 0.0f);
        }
    }
    else
    {
        const float rowW = SETTLEMENT_BUTTON_W * 2.0f + SETTLEMENT_BUTTON_GAP;
        modePos = Vec2(center.x - rowW * 0.5f, panelMin.y + 28.0f);
        restartPos = modePos + Vec2(SETTLEMENT_BUTTON_W + SETTLEMENT_BUTTON_GAP, 0.0f);
        if (_mode == Mode::Core)
            restartPos = Vec2(center.x - SETTLEMENT_BUTTON_W * 0.5f, panelMin.y + 28.0f);
    }
    _claimButton->setPosition(claimPos);
    _restartButton->setPosition(restartPos);
    _homeButton->setPosition(modePos);
    _nextButton->setPosition(nextPos);
    _claimRect = Rect(claimPos.x, claimPos.y, SETTLEMENT_BUTTON_W, SETTLEMENT_BUTTON_H);
    _restartRect = Rect(restartPos.x, restartPos.y, SETTLEMENT_BUTTON_W, SETTLEMENT_BUTTON_H);
    _homeRect = Rect(modePos.x, modePos.y, SETTLEMENT_BUTTON_W, SETTLEMENT_BUTTON_H);
    _nextRect = Rect(nextPos.x, nextPos.y, SETTLEMENT_BUTTON_W, SETTLEMENT_BUTTON_H);
}

void SettlementView::present(const Presentation& presentation)
{
    _mode = presentation.mode;
    _hasNextStage = presentation.hasNextStage;
    _victory = presentation.victory;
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
    _claimButton->setVisible(campaign && presentation.pendingReward);
    _homeButton->setVisible(_mode != Mode::Core &&
                                    (!campaign || !presentation.pendingReward));
    _restartButton->setVisible(!campaign || !presentation.pendingReward);
    _nextButton->setVisible(campaign && presentation.victory && !presentation.pendingReward &&
                                    presentation.hasNextStage);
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
    if (_claimButton->isVisible() && _claimRect.containsPoint(point)) return Action::Claim;
    if (_nextButton->isVisible() && _nextRect.containsPoint(point)) return Action::Next;
    if (_restartButton->isVisible() && _restartRect.containsPoint(point)) return Action::Restart;
    if (_homeButton->isVisible() && _homeRect.containsPoint(point)) return Action::Home;
    return Action::None;
}

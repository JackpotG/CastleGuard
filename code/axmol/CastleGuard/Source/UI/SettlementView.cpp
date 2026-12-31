#include "UI/SettlementView.h"

#include "UI/CodexRowView.h"
#include "UI/KingdomPanel.h"
#include "UI/KingdomArt.h"
#include "UI/IconFrames.h"
#include "UI/IconView.h"
#include "UI/StarRowView.h"

#include <algorithm>

using namespace ax;

namespace
{
constexpr float SETTLEMENT_BUTTON_W = 170.0f;
constexpr float SETTLEMENT_BUTTON_H = 68.0f;
constexpr float SETTLEMENT_BUTTON_GAP = 18.0f;
// 评级星行与怪物画像行各自占的高度，面板按需要加高，其余位置不动。
constexpr float STAR_BLOCK = 150.0f;
constexpr float CODEX_GAP = 14.0f;
}

void SettlementView::init(Scene* scene)
{
    _layer = Node::create();
    _layer->setVisible(false);
    scene->addChild(_layer, 20);

    _backdrop = PanelArt::create();
    _layer->addChild(_backdrop, 0);
    _panel = PanelArt::create();
    _layer->addChild(_panel, 1);
    constexpr const char* iconFrames[] = {IconFrames::RESULT_TARGET, IconFrames::RESULT_COIN,
                                          IconFrames::RESULT_CRYSTAL};
    for (size_t i = 0; i < _icons.size(); ++i)
    {
        _icons[i] = IconView::create();
        _icons[i]->show(iconFrames[i]);
        _layer->addChild(_icons[i], 2);
    }
    constexpr const char* captions[] = {"击杀", "金币", "水晶"};
    for (size_t i = 0; i < _values.size(); ++i)
    {
        _captions[i] = KingdomArt::label(_layer, captions[i], 0, 0, 22, KingdomPanel::pale, 3);
        _values[i] = KingdomArt::label(_layer, "", 0, 0, 31, KingdomPanel::ivory, 3);
    }

    _stars = StarRowView::create();
    _layer->addChild(_stars, 2);
    _codex = CodexRowView::create();
    _layer->addChild(_codex, 2);

    _title = KingdomArt::label(_layer, "", 0, 0, 34);
    _rewards = KingdomArt::label(_layer, "", 0, 0, 25);
    _rewards->setAlignment(TextHAlignment::CENTER);
    _totals = KingdomArt::label(_layer, "", 0, 0, 22, KingdomPanel::pale);

    using Style = KingdomPanel::Button;
    const auto makeButton = [&](Node*& node, Label*& label, const char* name, const char* icon, Style role) {
        auto* art = PanelArt::create();
        node = art;
        _layer->addChild(node, 2);
        KingdomPanel::button(art, {0, 0, SETTLEMENT_BUTTON_W, SETTLEMENT_BUTTON_H}, role);
        art->stamp(icon, {42, 34}, Color4F(KingdomPanel::gold));
        label = KingdomArt::label(node, name, 100, 34, 23);
    };
    makeButton(_restartButton, _restartLabel, "再来一局", panel_art::RESTART, Style::Secondary);
    makeButton(_nextButton, _nextLabel, "下一关", panel_art::NEXT, Style::Primary);
    makeButton(_homeButton, _homeLabel, "王城", panel_art::HOME, Style::Secondary);
}

void SettlementView::layout(const Vec2& origin, const Size& visibleSize)
{
    const float right = origin.x + visibleSize.width;
    const float top = origin.y + visibleSize.height;
    const bool campaign = _mode == Mode::Campaign;
    const float panelW = std::min(campaign ? 600.0f : 560.0f,
                                  visibleSize.width * 0.90f);
    const bool showSummary = campaign && !_totals->getString().empty();
    const bool starRow = campaign && !_stars->empty();
    const bool codexRow = campaign && !_codex->empty();
    const float extra = (starRow ? STAR_BLOCK : 0.0f) + (codexRow ? _codex->height() + CODEX_GAP : 0.0f);
    const float panelH = std::min((campaign ? (showSummary ? 480.0f : 424.0f) : 520.0f) + extra,
                                  visibleSize.height * (extra > 0 ? 0.92f : 0.76f));
    const Vec2 center(origin.x + visibleSize.width * 0.5f, origin.y + visibleSize.height * 0.5f);
    const Vec2 panelMin(center.x - panelW * 0.5f, center.y - panelH * 0.5f);
    const Vec2 panelMax(center.x + panelW * 0.5f, center.y + panelH * 0.5f);

    _backdrop->clear();
    _backdrop->fill(origin, Vec2(right, top), KingdomPanel::shade);
    _panel->clear();
    KingdomPanel::frame(_panel, Rect(panelMin, {panelW, panelH}));
    _title->setPosition(center.x, panelMax.y - 39);
    KingdomArt::fit(_title, _title->getString(), panelW * .37f);
    KingdomPanel::divider(_panel, {center.x, panelMax.y - 86}, panelW * .78f);
    if (!campaign)
    {
        KingdomPanel::crest(_panel, {center.x, panelMax.y - 164}, .76f);
        KingdomArt::fit(_rewards, _rewards->getString(), panelW - 68);
    }
    KingdomArt::fit(_totals, _totals->getString(), panelW - 72);
    _rewards->setVisible(!campaign);
    _rewards->setPosition(Vec2(center.x, center.y - 11));
    _totals->setPosition(Vec2(center.x, panelMin.y + 131));
    for (size_t i = 0; i < _values.size(); ++i)
    {
        _icons[i]->setVisible(campaign);
        _captions[i]->setVisible(campaign);
        _values[i]->setVisible(campaign);
    }

    _stars->setVisible(starRow);
    _codex->setVisible(codexRow);
    if (starRow)
    {
        _stars->setSpacing(std::min(165.0f, panelW * 0.28f));
        _stars->setPosition(center.x, panelMax.y - 86 - 58);
    }

    if (campaign)
    {
        const float iconY = panelMax.y - 164 - (starRow ? STAR_BLOCK : 0.0f);
        const float spacing = std::min(165.0f, panelW * 0.28f);
        const Vec2 target(center.x - spacing, iconY);
        const Vec2 coin(center.x, iconY);
        const Vec2 crystal(center.x + spacing, iconY);
        const Vec2 iconPositions[] = {target, coin, crystal};
        for (size_t i = 0; i < _values.size(); ++i)
        {
            const auto pos = iconPositions[i];
            KingdomPanel::inset(_panel, {pos.x - spacing * .46f, pos.y - 119, spacing * .92f, 176});
            _icons[i]->setPosition(pos);
            KingdomArt::fit(_values[i], _values[i]->getString(), spacing - 29.f);
            _captions[i]->setPosition(iconPositions[i] + Vec2(0.0f, -47.0f));
            _values[i]->setPosition(iconPositions[i] + Vec2(0.0f, -83.0f));
        }
        if (codexRow) _codex->setPosition(center.x, iconY - 119 - CODEX_GAP - _codex->height() * 0.5f);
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
    _title->setTextColor(presentation.victory ? KingdomPanel::gold : Color4B(255, 164, 129, 255));
    if (_mode == Mode::Core)
    {
        _rewards->setString(
            StringUtils::format("本局击杀  %d\n练习局不结算金币、水晶或关卡进度", presentation.result.kills));
        _totals->setString(
            StringUtils::format("现有金币 %d    水晶 %d", presentation.totalCoins,
                                presentation.totalCrystals));
    }
    else if (_mode == Mode::Endless)
    {
        _rewards->setString(
            StringUtils::format("守住 %d 波    击杀 %d\n金币 +%d", presentation.completedWaves,
                                presentation.result.kills, presentation.result.coinsEarned));
        _totals->setString(
            StringUtils::format("现有金币 %d    水晶 %d", presentation.totalCoins,
                                presentation.totalCrystals));
    }
    else
    {
        _rewards->setString("");
        _values[0]->setString(StringUtils::format("%d", presentation.result.kills));
        _values[1]->setString(StringUtils::format("+%d", presentation.result.coinsEarned));
        _values[2]->setString(StringUtils::format("+%d", presentation.result.crystalsEarned));
        _totals->setString(presentation.rewardName.empty()
                                         ? presentation.watchSummary : "已领取  " + presentation.rewardName);
    }
    if (_mode == Mode::Campaign)
    {
        _stars->show(presentation.stars, presentation.animate);
        _codex->show(presentation.result.codex);
    }
    else
    {
        _stars->clear();
        _codex->clear();
    }
    KingdomArt::fit(_restartLabel, restartText(), 88);
    const bool campaign = _mode == Mode::Campaign;
    _homeButton->setVisible(_mode != Mode::Core);
    _nextButton->setVisible(campaign && presentation.victory && presentation.hasNextStage);
    _homeLabel->setString(campaign ? "王城" : "主页");
    _visible = true;
    _layer->setVisible(true);
}

void SettlementView::hide()
{
    _stars->clear();  // 清掉未演完的落位，下一次打开从头开始
    _codex->clear();
    _visible = false;
    _layer->setVisible(false);
}

void SettlementView::blockForPreview()
{
    _visible = true;
    _layer->setVisible(false);
}

void SettlementView::update(float dt)
{
    if (_visible) _stars->update(dt);
}

bool SettlementView::skipReveal()
{
    return _visible && _stars->finish();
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

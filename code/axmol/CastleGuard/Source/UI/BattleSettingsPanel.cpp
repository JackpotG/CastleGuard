#include "UI/BattleSettingsPanel.h"

#include "UI/KingdomPanel.h"
#include "UI/KingdomArt.h"
#include "UI/BattleHudLayout.h"

#include <algorithm>
#include <cmath>

using namespace ax;

void BattleSettingsPanel::init(Scene* scene)
{
    _button = Node::create();
    KingdomArt::place(_button, "pause", 32.f, 32.f);
    scene->addChild(_button, 19);

    _panel = Node::create();
    _art = PanelArt::create();
    _panel->addChild(_art);
    _title = KingdomArt::label(_panel, "战斗暂停", 0, 0, 32, KingdomPanel::gold);
    _continue = KingdomArt::label(_panel, "继续战斗", 0, 0, 26);
    _city = KingdomArt::label(_panel, "返回王城", 0, 0, 26);
    _restart = KingdomArt::label(_panel, "重开本关", 0, 0, 26);
    _panel->setVisible(false);
    scene->addChild(_panel, 100);
}

void BattleSettingsPanel::layout(const Vec2& origin, const Size& visibleSize)
{
    const float right = origin.x + visibleSize.width;
    const float top = origin.y + visibleSize.height;
    const float scale = battle_hud_layout::headerScale(visibleSize);
    const Vec2 buttonPos(right - 87.f * scale, top - 81.f * scale);
    _button->setScale(scale);
    _button->setPosition(buttonPos);
    _buttonRect = Rect(buttonPos.x, buttonPos.y, 64.f * scale, 64.f * scale);

    const float panelW = std::min(480.0f, visibleSize.width * 0.86f);
    const float panelH = std::min(520.0f, visibleSize.height * 0.78f);
    const Vec2 center(origin.x + visibleSize.width * 0.5f,
                      origin.y + visibleSize.height * 0.5f);
    const Vec2 panelMin(center.x - panelW * 0.5f, center.y - panelH * 0.5f);
    const Vec2 panelMax(center.x + panelW * 0.5f, center.y + panelH * 0.5f);
    _art->clear();
    _art->fill(origin, Vec2(right, top), KingdomPanel::shade);
    KingdomPanel::frame(_art, {panelMin, {panelW, panelH}});
    _title->setPosition(center.x, panelMax.y - 39);
    KingdomPanel::crest(_art, {center.x, panelMax.y - panelH * .316f}, panelH / 520);
    KingdomPanel::divider(_art, {center.x, panelMax.y - panelH * .467f}, panelW * .8f);
    const float buttonW = panelW * 0.76f;
    const float buttonH = std::min(62.0f, panelH * 0.12f);
    const float buttonY[] = {panelMin.y + panelH * 0.38f,
                             panelMin.y + panelH * 0.22f,
                             panelMin.y + panelH * 0.06f};
    Rect* buttonRects[] = {&_continueRect, &_cityRect, &_restartRect};
    Label* labels[] = {_continue, _city, _restart};
    using Style = KingdomPanel::Button;
    const Style roles[] = {Style::Primary, Style::Secondary, Style::Danger};
    for (int i = 0; i < 3; ++i)
    {
        *buttonRects[i] = Rect(center.x - buttonW * 0.5f, buttonY[i], buttonW, buttonH);
        const auto& rect = *buttonRects[i];
        KingdomPanel::button(_art, rect, roles[i]);
        labels[i]->setPosition(Vec2(center.x, buttonY[i] + buttonH * 0.5f));
    }
}

void BattleSettingsPanel::show()
{
    _visible = true;
    _panel->setVisible(true);
}

void BattleSettingsPanel::hide()
{
    _visible = false;
    _panel->setVisible(false);
}

void BattleSettingsPanel::setButtonVisible(bool visible)
{
    _button->setVisible(visible);
}

void BattleSettingsPanel::setHomeName(const char* name, bool endBattle)
{
    if (_city) _city->setString(endBattle ? "结束并回城" : std::string("返回") + name);
}

BattleSettingsPanel::Action BattleSettingsPanel::actionAt(const Vec2& point) const
{
    if (_continueRect.containsPoint(point)) return Action::Continue;
    if (_cityRect.containsPoint(point)) return Action::City;
    if (_restartRect.containsPoint(point)) return Action::Restart;
    return Action::None;
}

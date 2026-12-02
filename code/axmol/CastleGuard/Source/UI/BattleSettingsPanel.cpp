#include "UI/BattleSettingsPanel.h"

#include <algorithm>
#include <cmath>

using namespace ax;

void BattleSettingsPanel::init(Scene* scene)
{
    _button = Node::create();
    auto* buttonArt = DrawNode::create();
    buttonArt->drawSolidRect(Vec2::ZERO, Vec2(64.0f, 64.0f),
                             Color4F(0.10f, 0.18f, 0.20f, 0.91f));
    buttonArt->drawRect(Vec2::ZERO, Vec2(64.0f, 64.0f),
                        Color4F(0.78f, 0.83f, 0.76f, 1.0f), 2.0f);
    const Vec2 gearCenter(32.0f, 39.0f);
    for (int i = 0; i < 8; ++i)
    {
        const float angle = i * 0.785398f;
        buttonArt->drawLine(gearCenter + Vec2(cosf(angle), sinf(angle)) * 12.0f,
                            gearCenter + Vec2(cosf(angle), sinf(angle)) * 17.0f,
                            Color4F::WHITE, 4.0f);
    }
    buttonArt->drawCircle(gearCenter, 10.0f, 0.0f, 20, false, Color4F::WHITE);
    buttonArt->drawSolidCircle(gearCenter, 3.0f, 0.0f, 12, Color4F::WHITE);
    _button->addChild(buttonArt);
    auto* buttonLabel = Label::createWithSystemFont("设置", "Arial", 17);
    buttonLabel->setPosition(Vec2(32.0f, 12.0f));
    _button->addChild(buttonLabel);
    scene->addChild(_button, 19);

    _panel = Node::create();
    _art = DrawNode::create();
    _panel->addChild(_art);
    const auto addLabel = [this](const char* text, int size, const Color4B& color) {
        auto* label = Label::createWithSystemFont(text, "Arial", size);
        label->setTextColor(color);
        _panel->addChild(label, 1);
        return label;
    };
    _title = addLabel("战斗设置", 34, Color4B::WHITE);
    _music = addLabel("音乐  待接入", 22, Color4B(155, 168, 169, 255));
    _effects = addLabel("音效  待接入", 22, Color4B(155, 168, 169, 255));
    _continue = addLabel("继续战斗", 27, Color4B::WHITE);
    _city = addLabel("返回王城", 27, Color4B::WHITE);
    _restart = addLabel("重开本关", 27, Color4B::WHITE);
    _panel->setVisible(false);
    scene->addChild(_panel, 100);
}

void BattleSettingsPanel::layout(const Vec2& origin, const Size& visibleSize)
{
    const float right = origin.x + visibleSize.width;
    const float top = origin.y + visibleSize.height;
    const Vec2 buttonPos(right - 80.0f, top - 156.0f);
    _button->setPosition(buttonPos);
    _buttonRect = Rect(buttonPos.x, buttonPos.y, 64.0f, 64.0f);

    const float panelW = std::min(480.0f, visibleSize.width * 0.86f);
    const float panelH = std::min(520.0f, visibleSize.height * 0.78f);
    const Vec2 center(origin.x + visibleSize.width * 0.5f,
                      origin.y + visibleSize.height * 0.5f);
    const Vec2 panelMin(center.x - panelW * 0.5f, center.y - panelH * 0.5f);
    const Vec2 panelMax(center.x + panelW * 0.5f, center.y + panelH * 0.5f);
    _art->clear();
    _art->drawSolidRect(origin, Vec2(right, top), Color4F(0.02f, 0.04f, 0.05f, 0.74f));
    _art->drawSolidRect(panelMin, panelMax, Color4F(0.10f, 0.17f, 0.18f, 0.98f));
    _art->drawRect(panelMin, panelMax, Color4F(0.70f, 0.78f, 0.70f, 1.0f), 3.0f);
    _title->setPosition(Vec2(center.x, panelMax.y - panelH * 0.10f));
    _music->setPosition(Vec2(center.x, panelMax.y - panelH * 0.25f));
    _effects->setPosition(Vec2(center.x, panelMax.y - panelH * 0.36f));
    const float buttonW = panelW * 0.76f;
    const float buttonH = std::min(62.0f, panelH * 0.12f);
    const float buttonY[] = {panelMin.y + panelH * 0.38f,
                             panelMin.y + panelH * 0.22f,
                             panelMin.y + panelH * 0.06f};
    Rect* buttonRects[] = {&_continueRect, &_cityRect, &_restartRect};
    Label* labels[] = {_continue, _city, _restart};
    const Color4F fills[] = {Color4F(0.20f, 0.44f, 0.38f, 1.0f),
                             Color4F(0.27f, 0.37f, 0.41f, 1.0f),
                             Color4F(0.44f, 0.29f, 0.27f, 1.0f)};
    for (int i = 0; i < 3; ++i)
    {
        *buttonRects[i] = Rect(center.x - buttonW * 0.5f, buttonY[i], buttonW, buttonH);
        const auto& rect = *buttonRects[i];
        _art->drawSolidRect(rect.origin, rect.origin + Vec2(rect.size.width, rect.size.height), fills[i]);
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

BattleSettingsPanel::Action BattleSettingsPanel::actionAt(const Vec2& point) const
{
    if (_continueRect.containsPoint(point)) return Action::Continue;
    if (_cityRect.containsPoint(point)) return Action::City;
    if (_restartRect.containsPoint(point)) return Action::Restart;
    return Action::None;
}

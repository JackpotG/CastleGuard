#include "Audio/SoundCue.h"
#include "UI/DevelopmentMenuPanel.h"

#include "UI/KingdomPanel.h"
#include "UI/KingdomArt.h"
#if CG_DEBUG_TOOLS

#include <algorithm>

using namespace ax;

namespace
{
constexpr float BUTTON_W = 166.0f;
constexpr float BUTTON_H = 56.0f;

}  // namespace

bool DevelopmentMenuPanel::init()
{
    if (!Node::init()) return false;

    _backdrop = PanelArt::create();
    _panel    = PanelArt::create();
    addChild(_backdrop, 0);
    addChild(_panel, 1);

    _title = ui::Text::create("开发模式", KingdomArt::fontName(), 34);
    _subtitle = ui::Text::create("选择本次要验证的玩法分支", KingdomArt::fontName(), 20);
    _subtitle->setTextColor(Color4B(184, 196, 215, 255));
    _title->setTextColor(KingdomPanel::gold);
    addChild(_title, 2);
    addChild(_subtitle, 2);

    const char* titles[3] = {"玩法核心", "闯关模式", "肉鸽模式"};
    const char* statuses[3] = {"稳定基线", "V1 可玩", "V1 实验"};
    const char* descriptions[3] = {
        "射箭、技能与完整波次验证",
        "王城养成与持续闯关",
        "无尽波次与局内随机增益",
    };
    const char* buttons[3] = {"进入验证", "开始闯关", "开始肉鸽"};
    const Color4B statusColors[3] = {
        Color4B(128, 235, 190, 255),
        Color4B(145, 202, 255, 255),
        Color4B(244, 175, 220, 255),
    };

    for (size_t i = 0; i < _views.size(); ++i)
    {
        auto& view = _views[i];
        view.background = PanelArt::create();
        view.title = ui::Text::create(titles[i], KingdomArt::fontName(), 29);
        view.title->setAnchorPoint(Vec2(0.0f, 0.5f));
        view.status = ui::Text::create(statuses[i], KingdomArt::fontName(), 17);
        view.status->setAnchorPoint(Vec2(1.0f, 0.5f));
        view.status->setTextColor(statusColors[i]);
        view.description = ui::Text::create(descriptions[i], KingdomArt::fontName(), 19);
        view.description->setAnchorPoint(Vec2(0.0f, 0.5f));
        view.description->setTextColor(Color4B(205, 214, 228, 255));
        view.description->ignoreContentAdaptWithSize(false);
        view.description->setTextHorizontalAlignment(TextHAlignment::LEFT);
        view.button = ui::Button::create();
        view.button->ignoreContentAdaptWithSize(false);
        view.button->setContentSize(Size(BUTTON_W, BUTTON_H));
        view.button->setTitleText(buttons[i]);
        view.button->setTitleFontName(KingdomArt::fontName());
        view.button->setTitleFontSize(22.0f);
        view.buttonBg = PanelArt::create();
        KingdomPanel::button(view.buttonBg, Rect(Vec2::ZERO, view.button->getContentSize()),
                             i == 1 ? KingdomPanel::Button::Primary : KingdomPanel::Button::Secondary);
        view.title->setTextColor(KingdomPanel::ivory);
        view.button->setTitleColor(Color3B(KingdomPanel::ivory));
        view.button->addClickEventListener([this, i](Object*) {
            sound::interfaceCue(sound::touch);
            if (!_choiceCallback) return;
            const DevelopmentMenuEntry entries[3] = {
                DevelopmentMenuEntry::Core,
                DevelopmentMenuEntry::Campaign,
                DevelopmentMenuEntry::Roguelike,
            };
            _choiceCallback(entries[i]);
        });

        addChild(view.background, 2);
        addChild(view.title, 3);
        addChild(view.status, 3);
        addChild(view.description, 3);
        addChild(view.buttonBg, 3);
        addChild(view.button, 4);
    }

    setVisible(false);
    return true;
}

void DevelopmentMenuPanel::layout(const Vec2& origin, const Size& visibleSize)
{
    const float panelW = std::min(690.0f, visibleSize.width * 0.94f);
    const float panelH = std::min(920.0f, visibleSize.height * 0.88f);
    const Vec2 center(origin.x + visibleSize.width * 0.5f, origin.y + visibleSize.height * 0.5f);
    const Vec2 panelMin(center.x - panelW * 0.5f, center.y - panelH * 0.5f);
    const Vec2 panelMax(center.x + panelW * .5f, center.y + panelH * .5f);

    _backdrop->clear();
    _backdrop->image("field", Rect(origin, visibleSize));
    _backdrop->fill(origin, origin + visibleSize, KingdomPanel::shade);
    _panel->clear();
    KingdomPanel::frame(_panel, Rect(panelMin, {panelW, panelH}));
    _title->setPosition(Vec2(center.x, panelMax.y - 38));
    _subtitle->setPosition(Vec2(center.x, panelMax.y - 82));
    const char* badges[] = {"mode-range", "mode-keep", "mode-endless"};
    const float rowW = panelW - 40.0f;
    const float rowH = (panelH - 144.0f) / 3.0f - 12.0f;
    for (size_t i = 0; i < _views.size(); ++i)
    {
        auto& view = _views[i];
        const float rowTop = panelMax.y - 116.0f - i * (rowH + 14.0f);
        const Vec2 rowMin(panelMin.x + 20.0f, rowTop - rowH);
        const Vec2 rowMax(rowMin.x + rowW, rowTop);
        view.background->clear();
        const float x = KingdomPanel::modeCard(view.background, Rect(rowMin, {rowW, rowH}), badges[i]);
        view.title->setPosition({x, rowMin.y + rowH * .64f});
        const float textRight = rowMax.x - BUTTON_W - 38;
        view.status->setPosition({textRight, rowMin.y + rowH * .64f});
        view.description->setTextAreaSize({std::max(120.f, textRight - x), 62});
        view.description->setTextVerticalAlignment(TextVAlignment::CENTER);
        view.description->setPosition({x, rowMin.y + rowH * .38f});
        const Vec2 buttonPos(rowMax.x - BUTTON_W * 0.5f - 18.0f, rowMin.y + rowH * 0.5f);
        view.button->setPosition(buttonPos);
        view.buttonBg->setPosition(buttonPos - Vec2(BUTTON_W * 0.5f, BUTTON_H * 0.5f));
    }
}

#endif

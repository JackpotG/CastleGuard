#include "Audio/SoundCue.h"
#include "UI/ModeSelectPanel.h"

#include "UI/KingdomPanel.h"
#include "UI/KingdomArt.h"
#include <algorithm>

using namespace ax;

namespace
{
constexpr float BUTTON_W = 190.0f;
constexpr float BUTTON_H = 58.0f;

}  // namespace

bool ModeSelectPanel::init()
{
    if (!Node::init()) return false;
    _backdrop = PanelArt::create();
    _panel    = PanelArt::create();
    addChild(_backdrop, 0);
    addChild(_panel, 1);
    _title = ui::Text::create("选择守城方式", KingdomArt::fontName(), 34);
    _subtitle = ui::Text::create("两种模式的奖励不共享局内状态", KingdomArt::fontName(), 21);
    _subtitle->setTextColor(Color4B(185, 198, 218, 255));
    _title->setTextColor(KingdomPanel::gold);
    addChild(_title, 2);
    addChild(_subtitle, 2);

    const char* titles[2] = {"推关养成", "无尽守城"};
    const char* descriptions[2] = {
        "持续闯关与王城养成",
        "无尽波次与本局临时增益",
    };
    for (size_t i = 0; i < _views.size(); ++i)
    {
        auto& view = _views[i];
        view.background = PanelArt::create();
        view.title = ui::Text::create(titles[i], KingdomArt::fontName(), 31);
        view.title->setAnchorPoint(Vec2(0.0f, 0.5f));
        view.description = ui::Text::create(descriptions[i], KingdomArt::fontName(), 21);
        view.description->setAnchorPoint(Vec2(0.0f, 0.5f));
        view.description->setTextColor(Color4B(205, 214, 228, 255));
        view.description->ignoreContentAdaptWithSize(false);
        view.description->setTextHorizontalAlignment(TextHAlignment::LEFT);
        view.button = ui::Button::create();
        view.button->ignoreContentAdaptWithSize(false);
        view.button->setContentSize(Size(BUTTON_W, BUTTON_H));
        view.button->setTitleText(i == 0 ? "开始推关" : "开始无尽");
        view.button->setTitleFontName(KingdomArt::fontName());
        view.button->setTitleFontSize(24.0f);
        view.buttonBg = PanelArt::create();
        KingdomPanel::button(view.buttonBg, Rect(Vec2::ZERO, view.button->getContentSize()),
                             i == 0 ? KingdomPanel::Button::Primary : KingdomPanel::Button::Secondary);
        view.title->setTextColor(KingdomPanel::ivory);
        view.button->setTitleColor(Color3B(KingdomPanel::ivory));
        view.button->addClickEventListener([this, i](Object*) {
            sound::interfaceCue(sound::touch);
            if (_choiceCallback) _choiceCallback(i == 1);
        });
        addChild(view.background, 2);
        addChild(view.title, 3);
        addChild(view.description, 3);
        addChild(view.buttonBg, 3);
        addChild(view.button, 4);
    }
    setVisible(false);
    return true;
}

void ModeSelectPanel::layout(const Vec2& origin, const Size& visibleSize)
{
    const float panelW = std::min(680.0f, visibleSize.width * 0.92f);
    const float panelH = std::min(760.0f, visibleSize.height * 0.82f);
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
    const char* badges[] = {"mode-keep", "mode-endless"};
    const float rowW = panelW - 48.0f;
    const float rowH = (panelH - 150.0f) * 0.5f - 12.0f;
    for (size_t i = 0; i < _views.size(); ++i)
    {
        auto& view = _views[i];
        const float rowTop = panelMax.y - 122.0f - i * (rowH + 16.0f);
        const Vec2 rowMin(panelMin.x + 24.0f, rowTop - rowH);
        const Vec2 rowMax(rowMin.x + rowW, rowTop);
        view.background->clear();
        const float x = KingdomPanel::modeCard(view.background, Rect(rowMin, {rowW, rowH}), badges[i]);
        view.title->setPosition({x, rowMin.y + rowH * .64f});
        const float textRight = rowMax.x - BUTTON_W - 38;
        view.description->setTextAreaSize({std::max(120.f, textRight - x), 62});
        view.description->setTextVerticalAlignment(TextVAlignment::CENTER);
        view.description->setPosition({x, rowMin.y + rowH * .38f});
        const Vec2 buttonPos(rowMax.x - BUTTON_W * 0.5f - 22.0f, rowMin.y + rowH * 0.5f);
        view.button->setPosition(buttonPos);
        view.buttonBg->setPosition(buttonPos - Vec2(BUTTON_W * 0.5f, BUTTON_H * 0.5f));
    }
}

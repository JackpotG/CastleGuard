#include "UI/ThreeChoicePanel.h"
#include "UI/Epigraph.h"
#include "UI/KingdomArt.h"

#include "UI/KingdomPanel.h"
#include "UI/IconFrames.h"
#include "UI/IconView.h"

#include <algorithm>

using namespace ax;

namespace
{
constexpr float PANEL_PADDING = 24.0f;
constexpr float CHOICE_GAP    = 14.0f;
constexpr float BUTTON_W      = 132.0f;
constexpr float BUTTON_H      = 54.0f;

// 奖励图标对应的图集帧；没有图标时返回 nullptr。矢量原稿在 IconArt。
const char* choiceFrame(ChoiceIcon icon)
{
    switch (icon)
    {
    case ChoiceIcon::Coins: return IconFrames::CHOICE_COINS;
    case ChoiceIcon::Crystals: return IconFrames::CHOICE_CRYSTALS;
    case ChoiceIcon::Supplies: return IconFrames::CHOICE_SUPPLIES;
    case ChoiceIcon::WallKit: return IconFrames::CHOICE_WALL_KIT;
    case ChoiceIcon::ManaCharm: return IconFrames::CHOICE_MANA_CHARM;
    case ChoiceIcon::None: break;
    }
    return nullptr;
}
}  // namespace

bool ThreeChoicePanel::init()
{
    if (!Node::init())
    {
        return false;
    }

    _backdrop = PanelArt::create();
    addChild(_backdrop, 0);
    _panel = PanelArt::create();
    addChild(_panel, 1);
    _title = ui::Text::create("", KingdomArt::fontName(), 32);
    _title->setTextColor(KingdomPanel::gold);
    addChild(_title, 2);
    _subtitle = ui::Text::create("", KingdomArt::fontName(), 21);
    _subtitle->setTextColor(KingdomPanel::pale);
    addChild(_subtitle, 2);

    for (size_t i = 0; i < _views.size(); ++i)
    {
        auto& view = _views[i];
        view.background = PanelArt::create();
        addChild(view.background, 2);
        view.icon = IconView::create();
        addChild(view.icon, 3);
        view.title = ui::Text::create("", KingdomArt::fontName(), 29);
        view.title->setAnchorPoint(Vec2(0.0f, 0.5f));
        addChild(view.title, 3);
        view.description = ui::Text::create("", KingdomArt::fontName(), 21);
        view.description->setAnchorPoint(Vec2(0.0f, 0.5f));
        view.description->setTextColor(KingdomPanel::pale);
        view.description->ignoreContentAdaptWithSize(false);
        view.description->setTextHorizontalAlignment(TextHAlignment::LEFT);
        addChild(view.description, 3);
        view.detail = ui::Text::create("", KingdomArt::fontName(), 19);
        view.detail->setAnchorPoint(Vec2(0.0f, 0.5f));
        view.detail->setTextColor(Color4B(250, 220, 125, 255));
        addChild(view.detail, 3);
        view.lore = Epigraph::create();
        addChild(view.lore, 3);

        view.button = ui::Button::create();
        view.button->ignoreContentAdaptWithSize(false);
        view.button->setContentSize(Size(BUTTON_W, BUTTON_H));
        view.button->setTitleText("选择");
        view.button->setTitleFontName(KingdomArt::fontName());
        view.button->setTitleFontSize(24.0f);
        view.buttonBg = PanelArt::create();
        KingdomPanel::button(view.buttonBg, Rect(Vec2::ZERO, view.button->getContentSize()));
        addChild(view.buttonBg, 3);
        view.button->addClickEventListener([this, i](Object*) {
            if (_choiceCallback)
            {
                _choiceCallback(i);
            }
        });
        addChild(view.button, 4);
    }

    setVisible(false);
    return true;
}

void ThreeChoicePanel::layout(const Vec2& origin, const Size& visibleSize)
{
    _lastOrigin      = origin;
    _lastVisibleSize = visibleSize;
    const float panelW = std::min(_iconLayout ? 590.0f : 660.0f,
                                  visibleSize.width * 0.92f);
    const float panelH = std::min(_iconLayout ? 610.0f : 880.0f,
                                  visibleSize.height * 0.86f);
    const Vec2 center(origin.x + visibleSize.width * 0.5f, origin.y + visibleSize.height * 0.5f);
    const Vec2 panelMin(center.x - panelW * 0.5f, center.y - panelH * 0.5f);
    const Vec2 panelMax(center.x + panelW * 0.5f, center.y + panelH * 0.5f);

    _backdrop->clear();
    _backdrop->fill(origin, origin + visibleSize, KingdomPanel::shade);
    _panel->clear();
    KingdomPanel::frame(_panel, Rect(panelMin, {panelW, panelH}));
    _title->setPosition(Vec2(center.x, panelMax.y - 39));
    _title->setScale(std::min(1.f, panelW * .38f / std::max(1.f, _title->getContentSize().width)));
    if (_iconLayout) KingdomPanel::divider(_panel, {center.x, panelMax.y - 78}, panelW * .77f);
    _subtitle->setPosition(Vec2(center.x, panelMax.y - 86.0f));
    _subtitle->setVisible(!_iconLayout);
    const float listTop    = panelMax.y - (_iconLayout ? 94.0f : 116.0f);
    const float listBottom = panelMin.y + 28.0f;
    const float rowH = (listTop - listBottom - CHOICE_GAP * 2.0f) / 3.0f;
    const float rowW = panelW - PANEL_PADDING * 2.0f;
    _choices = {center.x - rowW * .5f, listBottom, rowW, listTop - listBottom};
    for (size_t i = 0; i < _views.size(); ++i)
    {
        auto& view = _views[i];
        const float rowTop = listTop - i * (rowH + CHOICE_GAP);
        const Vec2 rowMin(panelMin.x + PANEL_PADDING, rowTop - rowH);
        const Vec2 rowMax(rowMin.x + rowW, rowTop);
        const auto accent8 = _cards[i].accent;
        const Color4F accent(accent8.r / 255.0f, accent8.g / 255.0f, accent8.b / 255.0f, 1.0f);
        view.background->clear();
        KingdomPanel::inset(view.background, Rect(rowMin, {rowW, rowH}));
        if (!_iconLayout) view.background->image("crest", {rowMax.x - 54, rowMax.y - 57, 33, 37}, {}, 120);

        if (_iconLayout)
        {
            const char* frame = choiceFrame(_cards[i].icon);
            const Vec2 iconCenter(rowMin.x + 62, rowMin.y + rowH * .5f);
            view.background->stamp(panel_art::ICON_BACK, iconCenter, Color4F(.08f,.16f,.21f,1));
            view.background->stamp(panel_art::ICON_RIM, iconCenter, accent);
            view.icon->setPosition(iconCenter);
            view.title->setTextColor(KingdomPanel::gold);
            if (frame) view.icon->show(frame);
            else view.icon->setVisible(false);
            view.title->setPosition(Vec2(rowMin.x + 112.0f, rowMin.y + rowH * 0.64f));
            view.description->setTextAreaSize(Size(rowW - 132.0f, 42.0f));
            view.description->setPosition(Vec2(rowMin.x + 112.0f, rowMin.y + rowH * 0.36f));
            view.detail->setVisible(false);
            view.lore->setVisible(false);
            view.button->setContentSize(Size(rowW, rowH));
            view.button->setPosition(Vec2(rowMin.x + rowW * 0.5f, rowMin.y + rowH * 0.5f));
            view.button->setTitleText("");
            view.buttonBg->setVisible(false);
            continue;
        }
        view.icon->setVisible(false);
        view.detail->setVisible(true);
        view.buttonBg->setVisible(true);
        view.button->setContentSize(Size(BUTTON_W, BUTTON_H));
        view.button->setTitleText("选择");

        const float textX = rowMin.x + 24.0f;
        view.title->setPosition(Vec2(textX, rowMax.y - 34.0f));
        view.title->setTextColor(accent8);
        const float textW = std::max(160.0f, rowW - BUTTON_W - 68.0f);
        view.description->setTextAreaSize(Size(textW, 58.0f));
        view.description->setPosition(Vec2(textX, rowMax.y - 80.0f));
        view.detail->setPosition(Vec2(textX, rowMin.y + 24.0f));
        const float noteW = rowW - 48;
        view.lore->layout(_cards[i].lore, noteW);
        const float noteH = view.lore->getContentSize().height;
        const bool fits = noteH > 0 && noteH + 154 <= rowH;
        view.lore->setVisible(fits);
        view.lore->setPosition(textX + noteW * .5f, rowMin.y + 12 + noteH * .5f);
        if (fits) view.detail->setPositionY(rowMin.y + 28 + noteH);

        const Vec2 buttonPos(rowMax.x - BUTTON_W * 0.5f - 20.0f, rowMin.y + rowH * 0.5f);
        view.button->setPosition(buttonPos);
        view.buttonBg->setPosition(buttonPos - Vec2(BUTTON_W * 0.5f, BUTTON_H * 0.5f));
    }
}

void ThreeChoicePanel::open(const std::string& title, const std::string& subtitle,
                            const std::array<ThreeChoiceCard, CHOICE_COUNT>& cards,
                            bool iconLayout)
{
    _cards = cards;
    _iconLayout = iconLayout;
    _title->setString(title);
    _subtitle->setString(subtitle);
    for (size_t i = 0; i < _views.size(); ++i)
    {
        _views[i].title->setString(_cards[i].title);
        _views[i].description->setString(_cards[i].description);
        _views[i].detail->setString(_cards[i].detail);
    }
    if (_lastVisibleSize.width > 0.0f && _lastVisibleSize.height > 0.0f)
    {
        layout(_lastOrigin, _lastVisibleSize);
    }
    setVisible(true);
}

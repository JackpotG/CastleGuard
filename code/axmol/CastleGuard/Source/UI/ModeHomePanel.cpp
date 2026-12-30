#include "Audio/SoundCue.h"
#include "UI/ModeHomePanel.h"

#include "UI/KingdomPanel.h"
#include "UI/KingdomArt.h"
#include "UI/KingdomCity.h"
#include "Battle/RunBuff.h"

#include "Scene/CastleWorldLayout.h"
#include "Progression/GameData.h"

#include <algorithm>

using namespace ax;

namespace
{
constexpr float PRIMARY_W = 300.0f;
constexpr float PRIMARY_H = 76.0f;
constexpr float SECONDARY_W = 260.0f;
constexpr float SECONDARY_H = 64.0f;

}  // namespace

ModeHomePanel* ModeHomePanel::create(ModeHomeKind kind)
{
    auto* panel = new ModeHomePanel();
    if (panel && panel->initWithKind(kind))
    {
        panel->autorelease();
        return panel;
    }
    AX_SAFE_DELETE(panel);
    return nullptr;
}

float ModeHomePanel::cityPanDistance(const Size& visibleSize)
{
    return castle_world_layout::cityPanDistance(visibleSize);
}

bool ModeHomePanel::initWithKind(ModeHomeKind kind)
{
    if (!Node::init()) return false;
    _kind = kind;

    if (_kind == ModeHomeKind::Campaign)
    {
        _city = KingdomCity::create();
        addChild(_city);
        setVisible(false);
        return true;
    }
    _backdrop = PanelArt::create();
    _accent = PanelArt::create();
    addChild(_backdrop, 0);
    addChild(_accent, 1);
    _eyebrow = ui::Text::create("王城战记", KingdomArt::fontName(), 20);
    _eyebrow->setTextColor(KingdomPanel::gold);
    _title = ui::Text::create("无尽守城", KingdomArt::fontName(), 36);
    _subtitle = ui::Text::create(StringUtils::format("每守住 %d 波，可挑选一项增益。", RunBuffModel::WAVES_PER_OFFER),
                                 KingdomArt::fontName(), 21);
    _subtitle->setTextColor(Color4B(190, 202, 220, 255));
    _wallet = ui::Text::create("", KingdomArt::fontName(), 24);
    _wallet->setTextColor(Color4B(242, 220, 135, 255));
    _progress = ui::Text::create("", KingdomArt::fontName(), 32);
    _combatSnapshot = ui::Text::create("", KingdomArt::fontName(), 21);
    _combatSnapshot->setTextColor(Color4B(180, 193, 212, 255));
    addChild(_eyebrow, 2);
    addChild(_title, 2);
    addChild(_subtitle, 2);
    addChild(_wallet, 2);
    addChild(_progress, 2);
    addChild(_combatSnapshot, 2);

    _startButton = ui::Button::create();
    _startButton->ignoreContentAdaptWithSize(false);
    _startButton->setContentSize(Size(PRIMARY_W, PRIMARY_H));
    _startButton->setTitleFontName(KingdomArt::fontName());
    _startButton->setTitleFontSize(29.0f);
    _startButtonBg = PanelArt::create();
    KingdomPanel::button(_startButtonBg, Rect(Vec2::ZERO, _startButton->getContentSize()));
    _startButton->addClickEventListener([this](Object*) {
        sound::interfaceCue(sound::touch);
        if (_startCallback) _startCallback();
    });
    addChild(_startButtonBg, 2);
    addChild(_startButton, 3);

    _workshopButton = ui::Button::create();
    _workshopButton->ignoreContentAdaptWithSize(false);
    _workshopButton->setContentSize(Size(SECONDARY_W, SECONDARY_H));
    _workshopButton->setTitleText("城堡工坊");
    _workshopButton->setTitleFontName(KingdomArt::fontName());
    _workshopButton->setTitleFontSize(25.0f);
    _workshopButtonBg = PanelArt::create();
    KingdomPanel::button(_workshopButtonBg, Rect(Vec2::ZERO, _workshopButton->getContentSize()),
                         KingdomPanel::Button::Secondary);
    _workshopButton->addClickEventListener([this](Object*) {
        sound::interfaceCue(sound::touch);
        if (_workshopCallback) _workshopCallback();
    });
    _workshopButton->setVisible(false);
    _workshopButtonBg->setVisible(false);
    addChild(_workshopButtonBg, 2);
    addChild(_workshopButton, 3);

    setVisible(false);
    return true;
}

void ModeHomePanel::layout(const Vec2& origin, const Size& visibleSize)
{
    if (_kind == ModeHomeKind::Campaign)
    {
        _city->layout(Rect(origin, visibleSize));
        return;
    }
    const Vec2 center(origin.x + visibleSize.width * 0.5f, origin.y + visibleSize.height * 0.5f);
    const float w = std::min(622.f, visibleSize.width * .9f);
    const float h = std::min(676.f, visibleSize.height * .92f);
    const float top = center.y + h * .5f;
    _backdrop->clear();
    _backdrop->image("field", Rect(origin, visibleSize));
    _backdrop->fill(origin, origin + visibleSize, KingdomPanel::shade);
    _accent->clear();
    KingdomPanel::frame(_accent, {center.x - w * .5f, top - h, w, h});
    _eyebrow->setPosition({center.x, top - 38});
    _title->setPosition({center.x, top - 94});
    _title->setTextColor(KingdomPanel::ivory);
    _accent->image("mode-endless", {center.x - 87, top - 306, 174, 174});
    _subtitle->setPosition({center.x, top - 325});
    KingdomPanel::divider(_accent, {center.x, top - 362}, w * .8f);
    _progress->setPosition({center.x, top - 408});
    _combatSnapshot->setPosition({center.x, top - 451});
    _wallet->setPosition({center.x, top - 495});
    const float primaryY = top - h + 83;
    _startButton->setPosition(Vec2(center.x, primaryY));
    _startButtonBg->setPosition(_startButton->getPosition() - Vec2(PRIMARY_W * 0.5f, PRIMARY_H * 0.5f));
    _workshopButton->setPosition(Vec2(center.x, primaryY - 92.0f));
    _workshopButtonBg->setPosition(_workshopButton->getPosition() -
                                   Vec2(SECONDARY_W * 0.5f, SECONDARY_H * 0.5f));
}

void ModeHomePanel::setAmounts(long long coins, int crystals)
{
    if (_city) _city->setAmounts(coins, crystals);
}

void ModeHomePanel::departAfterBell(std::function<void()> depart)
{
    if (!depart || _queuedDeparture) return;
    if (_city->awaitingBell()) _queuedDeparture = std::move(depart);
    else depart();
}

void ModeHomePanel::advanceCity(float dt)
{
    _city->advance(dt);
    // 玩家抢在光球前点击出征时保留这次点击。传令抵达即开始转场，不必再点一次。
    if (_queuedDeparture && !_city->awaitingBell())
    {
        auto depart = std::exchange(_queuedDeparture, {});
        depart();
    }
}

bool ModeHomePanel::handleCityTouch(const Vec2& point)
{
    if (!_city || !isVisible()) return false;
    if (_queuedDeparture) return true;
    const auto action = _city->touch(point);
    if (action != KingdomCity::Action::None)
        sound::interfaceCue(action == KingdomCity::Action::EnterBattle ? sound::gate : sound::touch);
    switch (action)
    {
    case KingdomCity::Action::EnterBattle: departAfterBell(_startCallback); break;
    case KingdomCity::Action::Tower: if (_oathCallback) _oathCallback(); break;
    case KingdomCity::Action::Workshop: if (_workshopCallback) _workshopCallback(); break;
    case KingdomCity::Action::None: break;
    }
    return true;
}

void ModeHomePanel::open(std::optional<bool> mounted)
{
    _queuedDeparture = {};
    refresh(mounted);
    stopAllActions();
    setPosition(Vec2::ZERO);
    setVisible(true);
}

void ModeHomePanel::refresh(std::optional<bool> mounted)
{
    const auto& data = GameData::getInstance();
    const auto& economy = data.economy();
    if (_city)
    {
        _city->setAmounts(economy.totalCoins(), economy.totalCrystals());
        _city->open(data.nextStage(), data.tower().machine.tier,
                    mounted.value_or(data.tower().orders.autoBow));
        return;
    }
    _wallet->setString(StringUtils::format("金币 %d     水晶 %d", economy.totalCoins(),
                                           economy.totalCrystals()));
    _combatSnapshot->setString(StringUtils::format("箭矢伤害 %d     多重箭 %d     城墙生命 %d",
                                                    data.arrowDamage(), data.multiShotCount(),
                                                    data.wallMaxHealth()));

    if (_kind == ModeHomeKind::Roguelike)
    {
        _progress->setString("整备出征");
        _startButton->setTitleText("开始新局");
    }
}

#include "Scene/MainScene.h"

#include "UI/KingdomCity.h"
#include "UI/ModeHomePanel.h"
#include "UI/ThreeChoicePanel.h"
#include "UI/UpgradePanel.h"

using namespace ax;
namespace
{
using T = GuideTarget;
}

int MainScene::readyGuideSpell() const
{
    const auto cost = GameData::getInstance().spellManaCostMultiplier();
    for (int slot = 0; slot < SKILL_COUNT; ++slot)
        if (isSkillAvailable(static_cast<SkillId>(slot)) && _skillResources.availability(slot, cost) ==
            SkillResources::Availability::Ready && _skillHud.buttonRect(slot).size.width > 0) return slot;
    return -1;
}

Rect MainScene::guideEnemy(const Rect& viewport) const
{
    // 出生线贴近顶栏，等怪物进入可瞄准区再暂停。优先选靠近城墙的目标。
    const float w = _guide.target() == T::Drag ? 206 : 134;
    Rect best;
    for (const auto& monster : _monsterPool)
    {
        if (!monster.interceptsArrows()) continue;
        const Vec2 point = monster.node->getPosition() + Vec2(0,monster.bodyR);
        if (point.y > viewport.getMaxY() - 170 || point.y < _combatHud.wallMeterRect().getMaxY() + 70) continue;
        if (best.size.width > 0 && point.y >= best.getMidY()) continue;
        const float left = std::clamp(point.x - w*.5f, viewport.getMinX()+8, viewport.getMaxX()-w-8);
        best = {left, point.y - 65, w, 130};
    }
    return best;
}

GuideSpot MainScene::cityGuideSpot(T step)
{
    auto* city = _campaignMenuPanel->city();
    if (step == T::LeaveShop && !_upgradePanel->isVisible()) return GuideSpot::done();
    if (step == T::LeaveTower && !_oathView.opened()) return GuideSpot::done();
    if (_upgradePanel->isVisible())
        return step == T::Workshop ? GuideSpot::done() : _upgradePanel->spot(step);
    if (_oathView.opened())
        return step == T::Tower ? GuideSpot::done() : _oathView.spot(step);
    return city->spot(step);
}

GuideSpot MainScene::battleGuideSpot(T step, const Rect& viewport)
{
    if (step == T::Pause)
        return _battleSettings.isVisible() ? GuideSpot::done() : GuideSpot{_battleSettings.pauseRect()};
    if (step == T::Resume)
        return !_battleSettings.isVisible() ? GuideSpot::done() : GuideSpot{_battleSettings.resumeRect()};
    if (step == T::SpellSlot)
        return _skillAim.active() ? GuideSpot::done() : GuideSpot{_skillHud.buttonRect(readyGuideSpell())};
    if (step == T::Auto || step == T::Miracle) return _oathView.spot(step);
    return {guideEnemy(viewport)};
}

void MainScene::updateGuide(float dt)
{
    const Rect viewport(_director->getVisibleOrigin(), _director->getVisibleSize());
    const auto& data = GameData::getInstance();
    // 手记教学要演示持盾兵，而它在闯关里很晚才登场。教学期间按完整记录显示，教学结束后恢复。
    if (_campaignMenuPanel)
        _campaignMenuPanel->city()->teachBook(_guide.teachingArchive());
    if (_campaignTransitioning || _oathView.modal() || _guardingFromCity || data.tower().trip.startMs)
        return _guide.hide();
    if (_guide.awaitingBattle())
    {
        if (_gameState != GameState::update || _briefingHold > 0 || _skillAim.active() ||
            (!_oath.automatic && guideEnemy(viewport).size.width == 0)) return _guide.hide();
        _guide.battle(data.highestClearedStage(), readyGuideSpell() >= 0,
                      _oathView.spot(T::Auto).area.size.width > 0, _oathView.spot(T::Miracle).area.size.width > 0,
                      _oath.automatic);
    }

    // 切页后同帧换到新目标，避免短暂放开底层按钮。
    for (int i = 0; i < 3 && _guide.target() != T::None; ++i)
    {
        const auto step = _guide.target();
        GuideSpot spot;
        if (step == T::Choices && _choicePanel->isVisible()) spot = {_choicePanel->choicesRect()};
        else if (step == T::Home && _settlementView.isVisible()) spot = {_settlementView.homeRect()};
        else if (isCampaignCityMenuOpen()) spot = cityGuideSpot(step);
        else if (_gameState == GameState::update || _battleSettings.isVisible())
        {
            if (_battleSettings.isVisible() && step != T::Pause && step != T::Resume) return _guide.hide();
            spot = battleGuideSpot(step, viewport);
            if (!spot.reached && spot.area.size.width == 0 && (step == T::Hold || step == T::Drag || step == T::Cast))
                return _guide.hide();
        }
        _guide.display(spot, viewport, dt);
        if (!spot.reached) break;
    }
}

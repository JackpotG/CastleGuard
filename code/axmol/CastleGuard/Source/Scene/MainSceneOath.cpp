#include "Scene/MainScene.h"
#include "base/EventType.h"
#include "base/EventListenerCustom.h"
#include "UI/ThreeChoicePanel.h"
#include "UI/UpgradePanel.h"
#include "UI/ModeHomePanel.h"
#include "UI/KingdomCity.h"
#include "UI/CastleWallView.h"
#include <cmath>
#include <chrono>

using namespace ax;
namespace
{
int64_t nowMs()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}
}

void MainScene::resetOath(bool continueControl)
{
    _pausedAt = 0;
    if (_mode->mode != GameMode::Campaign)
    {
        _oath = {};
        _oathBow.setControl(false);
        return;
    }
    const auto& data = GameData::getInstance();
    const auto& p = data.tower();
    const auto reason = data.attendanceAt(int(_levelIndex) + 1);
    _oath.begin(p, continueControl, _archer.heading());
    _oathBow.setControl(_oath.automatic);
    AXLOGI("[OathTower] stage={} attendance={} delegated={} mounted={}",
           _levelIndex + 1, int(reason), p.trip.active(), _oath.automatic);
}

void MainScene::advanceOath(float dt)
{
    _oath.miracles.advance(dt);
    const auto& data = GameData::getInstance();
    const auto& p = data.tower();
    if (!_oath.automatic)
    {
        _oath.rite.advance(dt, p, 0, -1);
        return;
    }
    _contacts.clear();
    for (const auto& m : _monsterPool)
    {
        if (!m.interceptsArrows()) continue;
        const Vec2 pos = m.node->getPosition();
        const float distance = (m.targetPos - pos).length();
        const float travel = m.state == MonsterState::Walk ? m.reach.travel(distance)
                                                           : (m.wanderTarget - pos).length();
        const auto& bolts = _castleDefense.bolts();
        const bool claimed = std::any_of(bolts.begin(), bolts.end(), [&](const auto& b) { return b.target == m.instanceId; });
        _contacts.push_back({m.instanceId, m.type, {pos + Vec2(0, m.bodyR), m.velocity, travel, m.bodyR,
                             m.guard.needsMagic() && !_oath.miracles.breaksShield(m.instanceId)}, distance, m.hp, claimed});
    }
    auto stats = currentCombatStats();
    const auto& tuning = _archer.tuning();
    const float speed = tuning.arrowSpeed * stats.arrowSpeedScale;
    const auto policy = p.rules.tuning.crisis(_wallHP, _wallMaxHP) ? oath::Policy::Wall : p.orders.priority;
    const auto aim = _oath.drive.advance(dt, p.machine, policy, _contacts, _archer.position(),
        _archer.scale(), speed, _archer.reloadRemaining(), _oath.rite.strained());
    _oath.coordinate(dt, p.machine, aim.id);
    _archer.aimAt(aim.point);
    if (aim.release && speed > 0)
    {
        stats.fireInterval = _oath.drive.interval(p.machine, stats.fireInterval);
        const auto volley = _aim.plan(_archer.position(), _archer.scale(), aim.point, stats.multiShotCount,
                                      speed, false, false);
        if (fireVolley(volley, stats)) _oath.recordTarget(aim.id, _contacts);
    }
    if (!_researchBattle) return;
    const float multiplier = data.spellManaCostMultiplier();
    const auto ready = [&](int i) {
        return _battleSpells[i] != ResearchSpellId::None &&
            _skillResources.availability(i, multiplier) == SkillResources::Availability::Ready &&
            _skillResources.mana() - multiplier * _battleSpellStats[i].mana >=
                p.orders.reserve * .01f * _skillResources.maximumMana();
    };
    int slot = -1;
    if (aim.id)
        for (int i = 0; i < ResearchSpellLoadout::COUNT; ++i)
            if (ready(i)) { slot = i; break; }
    const int spell = _oath.rite.advance(dt, p, _castleDefense.stats().towers, slot);
    if (spell < 0 || !ready(spell)) return;
    auto* m = livingMonster(aim.id);
    if (!m || !_skillResources.spend(spell, multiplier)) return;
    const auto pos = m->node->getPosition() + Vec2(0, m->bodyR);
    _researchCasts.schedule(_battleSpells[spell], _battleSpellStats[spell], {pos.x, pos.y}, CombatSource::Machine);
    if (researchSpellElement(_battleSpells[spell]) == SpellElement::Fire) _fireballs.launch(_archer.position(), pos);
    AXLOGI("[OathTower] mortal cast slot={}, sacrifice={}", spell, _oath.rite.sacrificed());
}

void MainScene::onOathKill(MonsterInstanceId id, MonsterType type)
{
    if (_mode->mode != GameMode::Campaign) return;
    if (isBossMonster(type)) _oath.result.slainBosses.insert(type);
    if (_oath.automatic) _oath.rite.onKill(GameData::getInstance().tower().rules.tuning);
    if (!_oath.miracles.marked(id)) return;
    MonsterInstanceId next = 0;
    for (const auto& m : _monsterPool)
        if (m.interceptsArrows()) { next = m.instanceId; break; }
    _oath.miracles.killed(id, next);
}

void MainScene::takeCommand()
{
    const bool crisis = GameData::getInstance().tower().rules.tuning.crisis(_wallHP, _wallMaxHP);
    if (!_oath.takeOver(crisis)) return;
    _oathBow.setControl(false, crisis);
    GameData::getInstance().takeCommand(false);
    AXLOGI("[OathTower] takeover crisis={}, reload={}", crisis, _archer.reloadRemaining());
}

void MainScene::invokeMiracle()
{
    auto& data = GameData::getInstance();
    const auto& p = data.tower();
    Monster* target = nullptr;
    for (auto& m : _monsterPool)
        if (m.interceptsArrows())
        {
            if (_oath.miracles.marked(m.instanceId)) { target = &m; break; }
            if (!target || m.node->getPositionY() < target->node->getPositionY()) target = &m;
        }
    auto& powers = _oath.miracles;
    const Vec2 origin = _archer.position();
    const Vec2 center = target ? target->node->getPosition() + Vec2(0, target->bodyR) : origin;
    const auto& t = p.rules.tuning;
    const auto effect = powers.invoke(p.faith, target ? target->instanceId : 0, _wallHP, _wallMaxHP, p.trip.active(), t);
    using Effect = oath::Miracles::Effect;
    if (effect == Effect::None) return;
    takeCommand();
    if (effect == Effect::Recall)
    {
        data.takeCommand(true);
        refreshEconomyHUD();
    }
    if (effect == Effect::Pierce || effect == Effect::Volley)
    {
        const Vec2 line(std::cos(_archer.heading()), std::sin(_archer.heading()));
        for (auto& m : _monsterPool)
        {
            if (!m.interceptsArrows() || _wallHP <= 0) continue;
            const Vec2 pos = m.node->getPosition() + Vec2(0, m.bodyR);
            const Vec2 d = pos - origin;
            if (effect == Effect::Pierce ? d.dot(line) <= 0 || std::abs(d.cross(line)) > m.bodyR + t.pierceMargin :
                                          (pos - center).lengthSquared() > t.volleyRadius * t.volleyRadius) continue;
            _effects.spawn(3, pos, 48, .45f);
            damageMonster(m, t.finisherDamage(data.arrowDamage()), DamageKind::Magic, CombatSource::Miracle);
        }
    }
    _effects.spawn(3, effect == Effect::Mark || effect == Effect::Volley ? center : origin, 110, .65f);
    AXLOGI("[OathTower] miracle={}", int(effect));
}

void MainScene::restoreExpedition()
{
    _eventDispatcher->addEventListenerWithSceneGraphPriority(
        EventListenerCustom::create(EVENT_COME_TO_BACKGROUND, [this](EventCustom*) {
            if (!_pausedAt) GameData::getInstance().suspendExpedition(nowMs());
            _expeditionClock.suspend();
        }), this);
    _eventDispatcher->addEventListenerWithSceneGraphPriority(
        EventListenerCustom::create(EVENT_COME_TO_FOREGROUND, [this](EventCustom*) {
            if (!_expeditionClock.wake()) return;
            _welcomePending = true;
            beginOfflineReturn();
        }), this);
    auto& data = GameData::getInstance();
    const auto& tower = data.tower();
    _welcomePending = data.highestClearedStage() > 0 || !tower.history.entries().empty() ||
                      tower.trip.active() || tower.journal.pending();
    if (data.expeditionStage())
    {
        beginOfflineReturn();
        launchExpedition();
    }
    else if (data.tower().journal.pending())
    {
        showCampaignMenu();
        _oathView.receipt(data.tower().journal, 0, true);
    }
    else showEntryMenu();
}

void MainScene::beginOfflineReturn()
{
    auto& data = GameData::getInstance();
    if (!data.tower().trip.startMs || _pausedAt) return;
    data.beginOfflineReturn(nowMs());
    AXLOGI("[OathTower] returning from offline stage={} until={}", data.expeditionStage(), data.tower().journal.until());
    if (_expeditionClock.cursor() && !_oathView.monitoring()) enterOathMonitor();
}

void MainScene::completeOfflineReturn()
{
    auto& data = GameData::getInstance();
    const auto& p = data.tower();
    if (!p.journal.catchingUp() ||
        (p.trip.active() && _expeditionClock.cursor() + oath::ExpeditionClock::STEP_MS <= p.journal.until())) return;
    const bool stoodDown = p.trip.active() && p.journal.capped();
    const auto returnedAt = p.journal.until();
    data.finishOfflineReturn();
    if (stoodDown) showCampaignMenu();
    if (p.trip.active())
    {
        // 从归来时刻暂停，补算耗时和查看战报的时间都不应吃掉救援窗口或整队倒计时。
        _pausedAt = returnedAt;
        if (!p.journal.pending()) resumeExpedition();
    }
    if (p.journal.pending())
    {
        const auto watch = watchStatus();
        _oathView.receipt(p.journal, 0, true, p.trip.active() ? &watch : nullptr);
        AXLOGI("[OathTower] offline receipt stage={} entries={}", p.report.stage, p.journal.entries().size());
    }
    else if (!p.trip.active()) showExpeditionResult();
}

void MainScene::launchExpedition()
{
    auto& data = GameData::getInstance();
    const auto& p = data.tower();
    const bool background = !_expeditionClock.cursor() || _oathView.monitoring();
    _expeditionClock.resume(p.trip.startMs, nowMs(), p.trip.regroupSeconds);
    const int stage = data.expeditionStage();
    if (stage <= 0)
    {
        data.recall(oath::Stop::Changed);
        showCampaignMenu();
        showExpeditionResult();
        return;
    }
    _levelIndex = stage - 1;
    _mode = &profileFor(GameMode::Campaign);
    if (_expeditionClock.regrouping())
    {
        // 等待期没有战场实体，不开局、不开怪、不消耗城防物资。
        clearField();
        _oathBow.setControl(true);
        _gameState = GameState::update;
        enterOathMonitor();
        AXLOGI("[OathTower] regroup before stage={} seconds={}", stage, p.trip.regroupSeconds);
        return;
    }
    startExpeditionBattle(background);
}

void MainScene::startExpeditionBattle(bool monitor)
{
    const auto& p = GameData::getInstance().tower();
    // Re-enter the uncommitted stage using its original spawn/critical sequence.
    srand(p.player ^ uint32_t(p.report.wins) * 2654435769u ^ uint32_t(_levelIndex));
    launchRun();
    if (monitor) enterOathMonitor();
}

void MainScene::enterOathMonitor()
{
    _campaignMenuPanel->open(_expeditionClock.regrouping() || _oath.automatic);
    const float pan = ModeHomePanel::cityPanDistance(_director->getVisibleSize());
    _campaignMenuPanel->setPosition(0,-pan);
    _worldRoot->setPosition(0,pan);
    _battleRoot->setVisible(false);
    setCombatControlsVisible(false);
    _briefing.hide();
    showOathMonitor();
}

void MainScene::pauseExpedition()
{
    _pausedAt = nowMs();
}
void MainScene::resumeExpedition()
{
    if (!_pausedAt) return;
    const auto now = nowMs();
    const int64_t delay = std::max<int64_t>(0, now - _pausedAt);
    _pausedAt = 0;
    auto& data = GameData::getInstance();
    data.delayExpedition(delay);
    _expeditionClock.postpone(delay);
}

void MainScene::updateExpedition()
{
    if (_oathView.modal() || _expeditionClock.suspended()) return;
    const auto& journal = GameData::getInstance().tower().journal;
    const auto target = journal.catchingUp() ? journal.until() : nowMs();
    if (_expeditionClock.finishRegroup(target)) startExpeditionBattle(true);
    const int steps = _expeditionClock.steps(target);
    for (int i = 0; i < steps && !_expeditionEnded; ++i)
    {
        _expeditionClock.tick();
        advanceBattle(oath::ExpeditionClock::STEP_MS * .001f);
    }
}

bool MainScene::canRescueExpedition() const
{
    const auto& p = GameData::getInstance().tower();
    return p.trip.startMs > 0 && !p.journal.catchingUp() && !_expeditionClock.regrouping() &&
           !_expeditionEnded && _gameState == GameState::update && _oath.automatic && _wallHP > 0 &&
           p.rules.tuning.crisis(_wallHP, _wallMaxHP);
}

OathView::WatchStatus MainScene::watchStatus() const
{
    const auto& p = GameData::getInstance().tower();
    const int backlog = int(std::max<int64_t>(0, p.journal.until() - _expeditionClock.cursor()) / 1000);
    return {int(_levelIndex + 1), int(_waveDirector.index() + 1),
            int(100.f * _wallHP / std::max(1, _wallMaxHP)), backlog,
            _expeditionClock.remainingSeconds(), _expeditionClock.elapsedSeconds(), canRescueExpedition()};
}

void MainScene::showOathMonitor()
{
    _oathView.monitor(GameData::getInstance().tower(), watchStatus());
}

void MainScene::refreshBattleHint()
{
    if (_guide.visible() || _gameState != GameState::update || _oathView.opened() || _campaignTransitioning || _briefingHold > 0)
        return _tutorialView.show();
    if (!_skillHud.hint().empty()) return _tutorialView.show(_skillHud.hint().c_str());
    if (_mode->mode != GameMode::Campaign || _skillAim.active()) return _tutorialView.show();
    // 危城时保留破封反馈。按住和拖动仍由手势教学独立带领。
    const bool alarm = _oath.automatic && GameData::getInstance().tower().rules.tuning.crisis(_wallHP, _wallMaxHP);
    _tutorialView.show(_tutorial.tactic(_oath.automatic || _oathBow.crisis()),
                       alarm ? "城墙告危 · 轻触战场，降临守城" : "");
}

void MainScene::updateOathView(float dt)
{
    const auto& p = GameData::getInstance().tower();
    const bool playing = _mode->mode == GameMode::Campaign && _gameState == GameState::update;
    if (_oathView.monitoring() && playing) showOathMonitor();
    _oathView.hud(playing && !_oathView.opened(), p, _oath, p.rules.tuning.crisis(_wallHP, _wallMaxHP));
    if (_battleSettings.isVisible()) return; // Keep the last bow pose and animation time while paused.
    const bool city = isCampaignCityMenuOpen();
    const int tier = city ? _campaignMenuPanel->city()->bowPose().tier : p.machine.tier;
    _castleWall->setColor(city || _oathView.monitoring() ? _campaignMenuPanel->city()->wallTint() : Color3B::WHITE);
    const bool watching = playing && !_oathView.monitoring();
    const auto reload = _archer.reloadPose();
    _archer.present(_oathBow.update(dt, watching, tier, _archer.heading(),
                                   reload, _archer.departingNock()));
    _oathBow.showCaption(dt, watching && _battleRoot->isVisible() && !_guide.visible() && !_oathView.opened()
                         && !_campaignTransitioning && _briefingHold <= 0 && !_skillAim.active() && _skillHud.hint().empty());
}

void MainScene::handleOathInput(OathView::Input input)
{
    if (_mode->mode != GameMode::Campaign || _campaignTransitioning) return;
    auto& data = GameData::getInstance();
    const auto& p = data.tower();
    using Command = OathView::Command;
    std::string message;
    bool success = false;
    if (p.journal.catchingUp()) return;
    switch (input.command)
    {
    case Command::None: return;
    case Command::Decline: _oathView.close(); return;
    case Command::Close:
        _oathView.close();
        if (isCampaignCityMenuOpen()) _campaignMenuPanel->city()->leaveTower(p.machine.tier, p.orders.autoBow);
        return;
    case Command::Answer:
    case Command::Summon:
        _oathView.close();
        beginCampaignBattle(input.command == Command::Answer);
        return;
    case Command::Review:
        _oathView.review(p.history, input.item);
        return;
    case Command::History:
        if (p.trip.active() && !_pausedAt) pauseExpedition();
        _oathView.receipt(p.journal, input.item, false);
        return;
    case Command::DismissReceipt:
    {
        const bool arriving = p.journal.pending();
        data.acknowledgeOfflineReturn();
        _oathView.close();
        if (p.trip.active())
        {
            resumeExpedition();
            showOathMonitor();
        }
        else if (arriving) showExpeditionResult();
        else _oathView.show(p, data.economy(), data.nextStage(), "", true);
        return;
    }
    case Command::Edit:
        success = data.towerAction(input.action, input.item);
        if (!success) message = "资源不足或尚未满足条件";
        else
        {
            message = OathView::feedback(input.action);
            if (input.action == oath::Action::Pray || input.action == oath::Action::Offer)
                _campaignMenuPanel->city()->queue(CityStory::Prayer);
            if (input.action == oath::Action::Auto || input.action == oath::Action::Promote)
                _campaignMenuPanel->city()->requestBow(p.machine.tier, p.orders.autoBow);
        }
        refreshEconomyHUD();
        break;
    case Command::Advance:
    case Command::Repeat:
        if (data.dispatch(input.command == Command::Advance ? oath::Order::Advance : oath::Order::Repeat, nowMs(), input.item))
        {
            _expeditionClock = {};
            _oathView.close();
            _campaignMenuPanel->departAfterBell([this] { launchExpedition(); });
            return;
        }
        message = data.pendingCampaignRewardStage() ? "请先领取首通奖励" : "此关无法派遣守军，请亲自出战";
        break;
    case Command::Rescue:
    case Command::Watch:
        if (!p.trip.startMs || _expeditionClock.regrouping() || _expeditionEnded) return;
        if (input.command == Command::Rescue)
        {
            if (!canRescueExpedition()) return;
            // 战报暂停时直接应召。保留本局战场，接弓会撤销后续派遣。
            data.acknowledgeOfflineReturn();
            _pausedAt = 0;
            AXLOGI("[OathTower] rescue stage={} wave={} elapsed={} wall={} arrows={} reload={}",
                   _levelIndex + 1, _waveDirector.index() + 1, _expeditionClock.elapsedSeconds(),
                   _wallHP, _oath.result.stats.machine.shots, _archer.reloadRemaining());
            takeCommand();
        }
        _oathView.close();
        hideCampaignMenu();
        setCombatControlsVisible(true);
        return;
    case Command::Monitor:
        if (!p.trip.startMs || _skillAim.active()) return;
        stopContinuousFire();
        enterOathMonitor();
        return;
    case Command::Stop:
    {
        const int delivered = data.recall(oath::Stop::Manual);
        message = StringUtils::format("已召回车队  ·  入库 +%d 金币", delivered);
        success = true;
        showCampaignMenu();
        break;
    }
    case Command::Toggle:
        if (_oath.automatic) takeCommand();
        else if (p.machine.tier && !_skillAim.active())
        {
            stopContinuousFire();
            _oath.engage(_archer.heading());
            _oathBow.setControl(_oath.automatic);
        }
        return;
    case Command::Invoke:
        invokeMiracle();
        return;
    default: break;
    }
    _oathView.show(p, data.economy(), data.nextStage(), message, false, success);
}

void MainScene::finishExpeditionStage()
{
    _expeditionEnded = false;
    auto& data = GameData::getInstance();
    if (data.expeditionStage()) launchExpedition();
    else
    {
        showCampaignMenu();
        if (data.tower().report.delivered > 0) _campaignMenuPanel->city()->queue(CityStory::Convoy);
        if (!data.tower().journal.catchingUp()) showExpeditionResult();
    }
}

void MainScene::showExpeditionResult()
{
    const auto& data = GameData::getInstance();
    const auto& report = data.tower().report;
    if (report.stop == oath::Stop::Vigil) return;
    const int next = data.nextStage();
    const auto reason = data.attendanceAt(next);
    if (report.requestsSummons(next, reason))
        _oathView.summons(reason, next);
    else
        _oathView.show(data.tower(), data.economy(), next, "守城结束", true);
}

// MainScene 里“关卡变化”这一块：精英词缀、战场规则、挑战目标。
// 规则本身（数值、判定、计时）在 Battle/EliteRules、Battle/BattleRules、Campaign/ChallengeTracker，
// 都是不依赖 Axmol 的纯代码并有单元测试；这里只把它们接到具体的怪物、技能和界面上。
#include "Scene/MainScene.h"

#include "Battle/BattleArt.h"
#include "Battle/BattleFrames.h"

#include <algorithm>
#include <cmath>

using namespace ax;

namespace
{
constexpr float BRIEFING_HOLD_SECONDS = 3.0f;  // 开战前停顿：横幅亮着、还不出怪
constexpr float AURA_BASE_OPACITY = 64.0f;
constexpr float AURA_PULSE_OPACITY = 36.0f;
}  // namespace

void MainScene::clearLevelModifiers()
{
    _rule = BattleRule::None;
    _challenge.begin({});
    _flankOrdinal = 0;
    _briefingHold = 0.0f;
    _skillResources.setRegenScale(1.0f);
    _briefing.hide();
}

void MainScene::applyLevelModifiers()
{
    clearLevelModifiers();
    if (_mode->waveSource != WaveSource::CampaignLevel) return;

    const auto& level = currentLevel();
    _rule = level.rule;
    _challenge.begin(level.challenge);
    if (_rule == BattleRule::ManaSurge) _skillResources.setRegenScale(_modifiers.manaSurge().regenScale);

    LevelBriefingView::Briefing briefing;
    if (_rule != BattleRule::None)
    {
        briefing.ruleName = _modifiers.text(_rule).name;
        briefing.ruleSummary = _modifiers.text(_rule).summary;
    }
    if (_challenge.active())
    {
        briefing.challengeName = _modifiers.text(_challenge.spec().kind).name;
        briefing.challengeSummary = _modifiers.challengeSummary(_challenge.spec());
    }
    if (briefing.empty()) return;
    _briefing.show(briefing);
    _briefingHold = BRIEFING_HOLD_SECONDS;
    AXLOGI("[Campaign][Modifiers] level briefing: stage={}, rule={}, challenge={}, target={}, arrowSpeedScale={}, "
           "manaRegenScale={}", _levelIndex + 1, battleRuleId(_rule), challengeKindId(_challenge.spec().kind),
           _challenge.spec().target, currentCombatStats().arrowSpeedScale,
           _rule == BattleRule::ManaSurge ? _modifiers.manaSurge().regenScale : 1.0f);
}

void MainScene::updateLevelModifiers(float delta)
{
    _briefing.tick(delta);
    if (_rule == BattleRule::None && !_challenge.active()) return;
    if (_briefingHold > 0.0f)
        _briefingHold = std::max(0.0f, _briefingHold - delta);
    else if (!_waveDirector.inFinalRest())
        _challenge.advance(delta);  // 挑战计时从开战起算，横幅停顿和最后一波后的休整都不算
    _briefing.setStatus(challengeStatusLine(), challengeFailed());
}

std::string MainScene::challengeStatusLine() const
{
    std::string line;
    if (_rule != BattleRule::None) line = "规则 " + _modifiers.text(_rule).name;
    if (!_challenge.active()) return line;
    if (!line.empty()) line += "　";
    const auto& spec = _challenge.spec();
    line += "挑战 " + _modifiers.text(spec.kind).name + " ";
    switch (spec.kind)
    {
    case ChallengeKind::SpellLimit:
        line += StringUtils::format("%d/%d", _challenge.spellsCast(), spec.target);
        break;
    case ChallengeKind::TimeLimit:
        line += StringUtils::format("%d/%d 秒", static_cast<int>(_challenge.elapsedSeconds()), spec.target);
        break;
    case ChallengeKind::CommandFirst:
        line += _challenge.commanderReachedWall() ? "号令已抵达城墙" : "进行中";
        break;
    default:
        break;
    }
    return line;
}

void MainScene::noteChallengeSpell()
{
    _challenge.recordSpell();
}

// 出生时挂词缀：数值修饰已在 setupMonster 里按 eliteModifiers 应用，这里只管状态和标记。
void MainScene::setupElite(Monster& m, EliteAffix affix)
{
    m.affix = affix;
    m.sinceDamage = 0.0f;
    m.commanded = false;
    if (affix == EliteAffix::None)
    {
        m.affixMark->setVisible(false);
        m.commandAura->setVisible(false);
        return;
    }
    m.affixMark->show(BattleFrames::affixMark(affix), m.bodyR);
    m.affixMark->setScale(1.0f);
    if (affix == EliteAffix::Command)
    {
        const float radius = _modifiers.command().radius;
        m.commandAura->show(BattleArt::ringFrameFor(radius), radius);
        m.commandAura->setColor(Color3B(255, 200, 64));
        m.commandAura->setOpacity(static_cast<uint8_t>(AURA_BASE_OPACITY));
        m.commandAura->setPosition(Vec2(0.0f, m.bodyR));  // 光环以身体中心为圆心
    }
    else
    {
        m.commandAura->setVisible(false);
    }
}

// 每帧：先算出谁在号令范围内，再让再生精英回血，最后刷新标记的脉冲。
void MainScene::updateEliteMonsters(float delta)
{
    bool anyElite = false;
    for (auto& m : _monsterPool)
    {
        m.commanded = false;
        anyElite = anyElite || (m.active && m.affix != EliteAffix::None);
    }
    if (!anyElite) return;

    const auto& command = _modifiers.command();
    for (const auto& commander : _monsterPool)
    {
        if (!commander.active || commander.state == MonsterState::Dead || commander.affix != EliteAffix::Command)
            continue;
        const Vec2 at = commander.node->getPosition();
        for (auto& other : _monsterPool)
        {
            if (!other.active || other.state == MonsterState::Dead || &other == &commander) continue;
            const Vec2 offset = other.node->getPosition() - at;
            if (withinCommandRange(offset.x, offset.y, command)) other.commanded = true;
        }
    }

    for (auto& m : _monsterPool)
    {
        if (!m.active || m.state == MonsterState::Dead || m.affix == EliteAffix::None) continue;
        const float pulse = std::sin(m.breathPhase * 2.0f);
        if (m.affix == EliteAffix::Regen)
        {
            const float healed = regenHeal(m.sinceDamage, delta, m.hp, m.maxHp, _modifiers.regen());
            m.hp += healed;
            // 回血时十字明显地一胀一缩，平时静止，玩家能分辨“它正在恢复”。
            m.affixMark->setScale(healed > 0.0f ? 1.0f + 0.18f * pulse : 1.0f);
        }
        else if (m.affix == EliteAffix::Command)
        {
            m.commandAura->setOpacity(static_cast<uint8_t>(AURA_BASE_OPACITY + AURA_PULSE_OPACITY * pulse));
        }
    }
}

// 精英增援：每波开始，在出生线上额外放出带词缀的精英，词缀按波次轮转。
void MainScene::spawnReinforcements(size_t waveIndex)
{
    const auto& reinforce = _modifiers.reinforce();
    for (int slot = 0; slot < reinforce.perWave; ++slot)
        spawnMonster(reinforce.monster, -1, "spawn", false, 0.0f, reinforcementAffix(waveIndex, slot));
    AXLOGI("[Campaign][Modifiers] reinforcements: stage={}, wave={}, count={}", _levelIndex + 1, waveIndex + 1,
           reinforce.perWave);
}

float MainScene::movementScale(const Monster& m) const
{
    return m.commanded ? _modifiers.command().speedScale : 1.0f;
}

int MainScene::attackPower(const Monster& m) const
{
    const float scale = m.commanded ? _modifiers.command().powerScale : 1.0f;
    return std::max(0, static_cast<int>(std::lround(static_cast<float>(m.actionPower) * scale)));
}

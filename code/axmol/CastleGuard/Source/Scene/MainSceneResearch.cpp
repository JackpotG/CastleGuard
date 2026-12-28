#include "Scene/MainScene.h"
#include "Scene/KingdomLayout.h"

#include <algorithm>
#include <cmath>

using namespace ax;

void MainScene::layoutResearchBattle(const Vec2& origin, const Size& size)
{
    _castleDefenseView.layout(Rect(origin, size), laneWallPos(0));
    _castleDefense.setTowerOrigins(_castleDefenseView.towerMuzzle(0), _castleDefenseView.towerMuzzle(1));
}

void MainScene::refreshCampaignFacilities()
{
    if (!isCampaignCityMenuOpen()) return;
    const auto& data = GameData::getInstance();
    const auto stats = data.usesResearchTree() ? data.castleDefenseStats() : CastleDefenseStats{};
    _castleDefenseView.setFacilities(stats.towers, stats.lavaWidth, data.tower().machine.tier > 0);
}

void MainScene::configureResearchBattle()
{
    const auto& data = GameData::getInstance();
    _researchBattle = _mode->usesResearchTree && data.usesResearchTree();
    _researchCasts.clear();
    std::vector<std::string> icons;
    if (_researchBattle)
    {
        _battleSpells = data.researchLoadout();
        std::array<float, SkillResources::COUNT> costs{}, cooldowns{1, 1, 1, 1};
        for (int slot = 0; slot < ResearchSpellLoadout::COUNT; ++slot)
        {
            _battleSpellStats[slot] = data.researchSpellStats(_battleSpells[slot]);
            costs[slot] = _battleSpellStats[slot].mana;
            cooldowns[slot] = _battleSpellStats[slot].cooldown;
            const auto* node = data.researchSpell(_battleSpells[slot]);
            icons.emplace_back(node && !node->icon.empty() ? node->icon : researchSpellKey(_battleSpells[slot]));
        }
        _skillResources.configure(data.attributeValue("mana_capacity"), costs, cooldowns);
        _castleDefense.reset(data.castleDefenseStats(), _castleDefenseView.towerMuzzle(0), _castleDefenseView.towerMuzzle(1));
    }
    else
    {
        _skillResources.configureLegacy();
        for (int i = 0; i < SkillResources::COUNT; ++i)
        {
            const auto& node = data.skillDefinition(static_cast<SkillId>(i));
            icons.push_back(node.icon.empty() ? node.key : node.icon);
        }
        _castleDefense.reset({}, {}, {});
    }
    _skillHud.configure(icons);
    const auto size = _director->getVisibleSize();
    const auto origin = _director->getVisibleOrigin();
    _skillHud.layout(origin, size);
    _tutorialView.layout(Rect(origin, size));
    const auto& defense = _castleDefense.stats();
    _castleDefenseView.setFacilities(defense.towers, defense.lavaWidth,
                                     _mode->mode == GameMode::Campaign && data.tower().machine.tier > 0);
    AXLOGI("[Progression] battle configured: research={}, towers={}, lavaWidth={}, manaCapacity={}",
        _researchBattle, _castleDefense.stats().towers, _castleDefense.stats().lavaWidth, _skillResources.maximumMana());
}

std::string MainScene::equippedSpellName(int slot) const
{
    if (slot < 0 || slot >= ResearchSpellLoadout::COUNT) return "空槽";
    const auto* node = GameData::getInstance().researchSpell(_battleSpells[slot]);
    return node ? node->name : "空槽";
}

void MainScene::resolveResearchBurst(const SpellBurst& burst)
{
    const auto element = researchSpellElement(burst.id);
    const Vec2 point(burst.position.x, burst.position.y);
    const float radius2 = burst.stats.radius * burst.stats.radius;
    for (auto& monster : _monsterPool)
    {
        if (!monster.active || monster.state == MonsterState::Dead) continue;
        const Vec2 center = monster.node->getPosition() + Vec2(0, monster.bodyR);
        if ((center - point).lengthSquared() > radius2) continue;
        if (!damageMonster(monster, static_cast<int>(std::ceil(burst.stats.damage)), DamageKind::Magic) || monster.state == MonsterState::Dead) continue;
        if (element == SpellElement::Ice) monster.researchStatus.freeze(burst.stats.duration);
        else if (element == SpellElement::Lightning) monster.researchStatus.lightning(burst.stats.duration);
        else monster.researchStatus.burn(burst.stats.secondaryDamage, burst.stats.duration);
    }
    const float visualRadius = std::min(burst.stats.radius, _director->getVisibleSize().width * .7f);
    _effects.spawn(element == SpellElement::Fire ? 0 : element == SpellElement::Ice ? 1 : 3,
        point, visualRadius, element == SpellElement::Ice ? .8f : .4f);
}

void MainScene::updateResearchBattle(float delta)
{
    for (const auto& burst : _researchCasts.advance(delta)) resolveResearchBurst(burst);
    if (_oath.needsFirstShot()) return;
    std::vector<DefenseTarget> targets;
    for (const auto& monster : _monsterPool)
    {
        if (!monster.active || monster.state == MonsterState::Dead) continue;
        const Vec2 p = monster.node->getPosition() + Vec2(0, monster.bodyR);
        targets.push_back({monster.instanceId, {p.x, p.y},
            (monster.targetPos - monster.node->getPosition()).length(),
            monster.type != MonsterType::Flyer && !isBossMonster(monster.type)});
    }
    if (_oath.coordinates(GameData::getInstance().tower()))
        for (auto& target : targets)
            if (auto* m = livingMonster(target.id))
                target.priority = m->guard.needsMagic() ? 2 : (target.id == _oath.commanded ? 0 : 1);
    for (const auto& hit : _castleDefense.advance(delta, targets, _oath.rite.busyTower() ? 1 : 0))
    {
        if (auto* monster = livingMonster(hit.id))
            damageMonster(*monster, hit.damage, hit.kind);
    }
    _castleDefenseView.drawProjectiles(_castleDefense.bolts());
}

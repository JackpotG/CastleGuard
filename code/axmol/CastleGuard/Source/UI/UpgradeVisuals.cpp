#include "UI/UpgradeVisuals.h"

#include "UI/KingdomPanel.h"
#include "Progression/GameData.h"
#include "UI/IconFrames.h"
#include "UI/IconShapes.h"
#include "UI/ProgressionIcons.h"

#include <algorithm>

using namespace ax;

namespace UpgradeVisuals
{
std::string attributeLabel(const UpgradeAttribute& attribute)
{
    // 游戏节点空间有限；简短展示名按稳定键查找，不依赖属性目录的数量或顺序。
    static const std::pair<const char*, const char*> labels[] = {
        {"arrow_damage", "伤害"}, {"fire_rate", "间隔倍率"}, {"multi_shot", "箭数"},
        {"wall_health", "生命"}, {"heavy_strike", "击退"}, {"precision", "暴击概率"},
        {"mana_flow", "回蓝/秒"}, {"wall_armor", "护甲"}, {"spell_efficiency", "耗蓝倍率"},
        {"reflection_flat", "固定反伤"}, {"reflection_ratio", "扣血反伤"},
        {"reflection_incoming_ratio", "伤害反伤"}};
    for (const auto& [key, label] : labels)
        if (attribute.key == key) return label;
    return attribute.name;
}

std::string valueText(const UpgradeDefinition& definition, int level)
{
    if (definition.spell.present())
    {
        if (level == 0) return "尚未习得";
        const auto& stats = definition.spell.at(level);
        std::string text = StringUtils::format("伤害 %.0f × %d\n耗蓝 %.0f\n冷却 %.1f 秒\n", stats.damage, stats.pulses, stats.mana, stats.cooldown);
        text += stats.radius >= 9999 ? "全场" : StringUtils::format("范围 %.0f", stats.radius);
        if (stats.duration > 0) text += StringUtils::format("\n持续 %.1f 秒", stats.duration);
        if (stats.secondaryDamage > 0) text += StringUtils::format("\n燃烧 %.0f / 秒", stats.secondaryDamage);
        return text;
    }
    std::string result = definition.abilities.hasReflection() ? (level > 0 ? "反伤能力" : "反伤·未解锁") : "";
    for (const auto& effect : definition.effects)
    {
        if (!result.empty()) result += "\n";
        const auto& attributes = GameData::getInstance().upgradeAttributes();
        const auto found = std::find_if(attributes.begin(), attributes.end(), [&](const auto& a) { return a.key == effect.attribute; });
        if (found == attributes.end()) continue;
        const float value = definition.effectValueAtLevel(effect, level);
        const bool percent = effect.operation != "multiply" &&
            (effect.attribute == "precision" || effect.attribute == "reflection_ratio" || effect.attribute == "reflection_incoming_ratio");
        result += attributeLabel(*found) + StringUtils::format(effect.operation == "multiply" ? " ×%.3g" :
            percent ? (effect.operation == "add" ? " %+.3g%%" : " %.3g%%") :
            effect.operation == "add" ? " %+.3g" : " %.3g", percent ? value * 100 : value);
    }
    return result;
}

namespace
{
// 养成节点或技能的图标线索：显式图标 id、稳定键、首个效果的属性键。矢量图与图集帧都按它解析。
struct IconHints { std::string icon, key, attribute; };

IconHints iconHints(int id, bool skill)
{
    const auto& data = GameData::getInstance();
    if (skill)
    {
        const auto& definition = data.skillDefinition(static_cast<SkillId>(id));
        return {definition.icon, definition.key, ""};
    }
    const auto& definition = data.upgradeDefinition(static_cast<UpgradeId>(id));
    return {definition.icon, definition.key,
            definition.effects.empty() ? "" : definition.effects.front().attribute};
}
}

std::string iconFrame(int id, bool skill)
{
    const auto hints = iconHints(id, skill);
    return IconFrames::progression(ProgressionIcons::resolve(hints.icon, hints.key, hints.attribute));
}

std::string statusFrame(StatusIcon icon, int radius)
{
    return IconFrames::status(icon == StatusIcon::Lock ? "lock" : icon == StatusIcon::Check ? "check" : "up", radius);
}

std::string currencyFrame(Currency currency, int radius)
{
    return IconFrames::currency(currency == Currency::Coins ? "coins" : "crystals", radius);
}

void drawCurrency(DrawNode* art, Currency currency, const Vec2& center, float radius)
{
    if (currency == Currency::Coins)
    {
        art->drawSolidCircle(center, radius, 0, 24, Color4F(.78f, .58f, .22f, 1));
        art->drawCircle(center, radius * .7f, 0, 24, false, Color4F(1, .85f, .44f, 1), 1.5f);
        art->drawLine(center + Vec2(0, -radius * .4f), center + Vec2(0, radius * .4f),
                      Color4F(1, .85f, .44f, 1), 2);
        return;
    }
    const Vec2 vertices[] = {center + Vec2(0, radius), center + Vec2(radius * .7f, radius * .3f),
        center + Vec2(radius * .6f, -radius * .4f), center + Vec2(0, -radius),
        center + Vec2(-radius * .6f, -radius * .4f), center + Vec2(-radius * .7f, radius * .3f)};
    art->drawSolidPoly(vertices, 6, Color4F(.38f, .72f, .84f, 1));
    art->drawPoly(vertices, 6, true, Color4F(.70f, .94f, 1, 1), 1);
    art->drawLine(center + Vec2(0, radius * .7f), center + Vec2(0, -radius * .65f),
                  Color4F(.70f, .94f, 1, 1), 1);
}

namespace
{
// 挂锁：U 形锁梁（半圆加两条直腿）、圆角锁身、锁孔。锁孔是压在锁身上的半透明深色，所以着色后仍是同一色相的深一档，
// 在任何底色上都读得出来。图形全部按半径比例给出，线宽随半径变，所以这一族只有 6 至 8 三个半径，且按 4 倍烘焙。
void drawPadlock(DrawNode* art, const Vec2& center, float radius, const Color4F& color)
{
    using namespace icon_shapes;
    const float r = radius;
    const Vec2 shackleCenter = center + Vec2(0, r * .30f);
    const float shackleMid = r * .34f, shackleThickness = r * .27f;
    auto shackle = arcBand(shackleCenter, shackleMid, shackleThickness, 0.0f, 180.0f, false, false, 5.0f);
    // 两条腿：从圆弧的两端垂直向下伸进锁身。
    for (const float side : {-1.0f, 1.0f})
        shackle.push_back({shackleCenter + Vec2(side * (shackleMid - shackleThickness * .5f), 0),
                           shackleCenter + Vec2(side * (shackleMid + shackleThickness * .5f), 0),
                           center + Vec2(side * (shackleMid + shackleThickness * .5f), r * .06f),
                           center + Vec2(side * (shackleMid - shackleThickness * .5f), r * .06f)});
    const auto body = roundedRect(center + Vec2(-r * .74f, -r * .80f), center + Vec2(r * .74f, r * .10f), r * .22f);
    const Color4F hole(0.0f, 0.0f, 0.0f, 0.55f);
    const icon_shapes::Polygon stem{center + Vec2(-r * .07f, -r * .26f), center + Vec2(r * .07f, -r * .26f),
                       center + Vec2(r * .12f, -r * .62f), center + Vec2(-r * .12f, -r * .62f)};
    paint(art, {part(std::move(shackle), color, false), part(body, color, false),
                part(disc(center + Vec2(0, -r * .30f), r * .17f, 16), hole, false), part(stem, hole, false)},
          Vec2::ZERO);
}
}  // namespace

void drawStatus(DrawNode* art, StatusIcon icon, const Vec2& center, float radius, const Color4F& color)
{
    if (icon == StatusIcon::Check)
    {
        art->drawLine(center + Vec2(-radius * .7f, 0), center + Vec2(-radius * .15f, -radius * .5f), color, 2);
        art->drawLine(center + Vec2(-radius * .15f, -radius * .5f), center + Vec2(radius * .8f, radius * .6f), color, 2);
    }
    else if (icon == StatusIcon::Lock)
    {
        drawPadlock(art, center, radius, color);
    }
    else
    {
        art->drawLine(center + Vec2(-radius * .65f, -radius * .2f), center + Vec2(0, radius * .45f), color, 2);
        art->drawLine(center + Vec2(0, radius * .45f), center + Vec2(radius * .65f, -radius * .2f), color, 2);
    }
}

Color4F drawNodeFrame(PanelArt* art, NodeState state, bool affordable, bool selected, Color4B& text)
{
    const bool locked = state == NodeState::Locked;
    const bool available = state == NodeState::Available;
    const bool ready = available && affordable;
    const Color4F line = locked ? Color4F(.52f, .66f, .72f, 1) :
                         ready ? Color4F(.54f, .96f, .80f, 1) : BRASS;
    text = locked ? MUTED : ready ? GREEN : available ? WARNING : TEXT;
    art->clear();
    art->image(locked ? "tile-locked" : ready ? "tile-ready" : "tile-lit",
               {-NODE_WIDTH * .5f, -NODE_HEIGHT * .5f, NODE_WIDTH, NODE_HEIGHT});
    if (selected) art->image("tile-focus", {-74, -65, 148, 130});
    const Vec2 badge = BADGE_POSITION;
    art->stamp(panel_art::BADGE_BACK, badge, Color4F(.08f, .12f, .10f, 1));
    art->stamp(panel_art::BADGE_RIM, badge, line);
    return line;
}

void drawButton(PanelArt* art, const Size& size, bool enabled)
{
    art->clear();
    KingdomPanel::button(art, Rect(Vec2::ZERO, size),
                         enabled ? KingdomPanel::Button::Primary : KingdomPanel::Button::Disabled);
}
}

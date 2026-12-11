#include "UI/UpgradeVisuals.h"
#include "Progression/GameData.h"
#include "UI/IconFrames.h"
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

void drawIcon(DrawNode* graphic, int id, bool skill, float radius, const Color4F& color)
{
    const auto hints = iconHints(id, skill);
    ProgressionIcons::draw(graphic, hints.icon, hints.key, hints.attribute, radius, color.a);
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

void drawFrame(DrawNode* art, const Rect& bounds, const Color4F& fill)
{
    const Vec2 lo(bounds.getMinX(), bounds.getMinY()), hi(bounds.getMaxX(), bounds.getMaxY());
    art->drawSolidRect(lo + Vec2(0, -5), hi + Vec2(0, -5), Color4F(.025f, .035f, .03f, .65f));
    art->drawSolidRect(lo, hi, fill);
    art->drawRect(lo, hi, BRASS, 2);
    art->drawRect(lo + Vec2(5, 5), hi - Vec2(5, 5), Color4F(.28f, .30f, .25f, 1), 1);
    for (float x : {lo.x + 10, hi.x - 10})
        for (float y : {lo.y + 10, hi.y - 10})
            art->drawSolidCircle(Vec2(x, y), 2, 0, 8, BRASS);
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

void drawStatus(DrawNode* art, StatusIcon icon, const Vec2& center, float radius, const Color4F& color)
{
    if (icon == StatusIcon::Check)
    {
        art->drawLine(center + Vec2(-radius * .7f, 0), center + Vec2(-radius * .15f, -radius * .5f), color, 2);
        art->drawLine(center + Vec2(-radius * .15f, -radius * .5f), center + Vec2(radius * .8f, radius * .6f), color, 2);
    }
    else if (icon == StatusIcon::Lock)
    {
        art->drawCircle(center + Vec2(0, radius * .3f), radius * .48f, 0, 16, false, color, 2);
        art->drawSolidRect(center + Vec2(-radius * .7f, -radius * .7f), center + Vec2(radius * .7f, radius * .25f), color);
    }
    else
    {
        art->drawLine(center + Vec2(-radius * .65f, -radius * .2f), center + Vec2(0, radius * .45f), color, 2);
        art->drawLine(center + Vec2(0, radius * .45f), center + Vec2(radius * .65f, -radius * .2f), color, 2);
    }
}

void drawButton(DrawNode* art, const Size& size, bool enabled)
{
    art->clear();
    drawFrame(art, Rect(Vec2::ZERO, size), enabled ? Color4F(.22f, .38f, .29f, 1)
                                                               : Color4F(.17f, .20f, .18f, 1));
    art->drawLine(Vec2(9, size.height - 8), Vec2(size.width - 9, size.height - 8),
                  enabled ? Color4F(.47f, .60f, .39f, 1) : Color4F(.30f, .33f, .28f, 1), 1);
}
}

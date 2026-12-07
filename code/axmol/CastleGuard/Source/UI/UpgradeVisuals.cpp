#include "UI/UpgradeVisuals.h"
#include "Progression/GameData.h"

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
    std::string result = definition.abilities.hasReflection() ? (level > 0 ? "反伤能力" : "反伤·未解锁") : "";
    for (const auto& effect : definition.effects)
    {
        if (!result.empty()) result += "\n";
        const auto& attributes = GameData::getInstance().upgradeAttributes();
        const auto found = std::find_if(attributes.begin(), attributes.end(), [&](const auto& a) { return a.key == effect.attribute; });
        if (found == attributes.end()) continue;
        const float value = effect.values[std::clamp(level, 0, definition.maxLevel())];
        const bool percent = effect.operation != "multiply" &&
            (effect.attribute == "precision" || effect.attribute == "reflection_ratio" || effect.attribute == "reflection_incoming_ratio");
        result += attributeLabel(*found) + StringUtils::format(effect.operation == "multiply" ? " ×%.3g" :
            percent ? (effect.operation == "add" ? " %+.3g%%" : " %.3g%%") :
            effect.operation == "add" ? " %+.3g" : " %.3g", percent ? value * 100 : value);
    }
    return result;
}

void drawIcon(DrawNode* graphic, int id, bool skill, float radius, const Color4F& color)
{
    const float s = radius * 0.48f;
    if (skill)
    {
        switch (static_cast<SkillId>(id))
        {
        case SkillId::Fireball:
            graphic->drawSolidCircle(Vec2::ZERO, s * 0.55f, 0, 16, color);
            graphic->drawSolidTriangle(Vec2(-s, -s), Vec2(0, s), Vec2(s, -s), color, color);
            return;
        case SkillId::Freeze:
            graphic->drawLine(Vec2(-s, 0), Vec2(s, 0), color, 3);
            graphic->drawLine(Vec2(0, -s), Vec2(0, s), color, 3);
            graphic->drawLine(Vec2(-s * 0.7f, -s * 0.7f), Vec2(s * 0.7f, s * 0.7f), color, 2);
            graphic->drawLine(Vec2(-s * 0.7f, s * 0.7f), Vec2(s * 0.7f, -s * 0.7f), color, 2);
            return;
        case SkillId::ArrowRain:
            for (int i = -1; i <= 1; ++i)
            {
                const float x = i * s * 0.7f;
                graphic->drawLine(Vec2(x, s), Vec2(x, -s * 0.55f), color, 2);
                graphic->drawSolidTriangle(Vec2(x - 4, -s * 0.45f), Vec2(x + 4, -s * 0.45f),
                                           Vec2(x, -s), color, color);
            }
            return;
        case SkillId::Lightning:
            graphic->drawSolidTriangle(Vec2(0, s), Vec2(-s * 0.65f, -s * 0.1f),
                                       Vec2(s * 0.15f, -s * 0.1f), color, color);
            graphic->drawSolidTriangle(Vec2(-s * 0.1f, s * 0.1f), Vec2(s * 0.65f, s * 0.1f),
                                       Vec2(-s * 0.25f, -s), color, color);
            return;
        default: break;
        }
    }
    const auto& data = GameData::getInstance();
    const auto& effects = data.upgradeDefinition(static_cast<UpgradeId>(id)).effects;
    const auto& attributes = data.upgradeAttributes();
    const auto attribute = std::find_if(attributes.begin(), attributes.end(), [&](const auto& a) {
        return !effects.empty() && a.key == effects.front().attribute;
    });
    const auto icon = static_cast<UpgradeId>(std::distance(attributes.begin(), attribute));
    switch (icon)
    {
    case UpgradeId::ArrowDamage:
        graphic->drawLine(Vec2(-s * 0.7f, -s), Vec2(s * 0.6f, s * 0.6f), color, 4);
        graphic->drawSolidTriangle(Vec2(s * 0.2f, s), Vec2(s, s * 0.2f),
                                   Vec2(s * 0.65f, s * 0.7f), color, color);
        graphic->drawLine(Vec2(-s, -s * 0.5f), Vec2(-s * 0.3f, -s * 0.8f), color, 3);
        break;
    case UpgradeId::HeavyStrike:
        graphic->drawLine(Vec2(-s * 0.45f, -s), Vec2(s * 0.35f, s * 0.6f), color, 4);
        graphic->drawSolidRect(Vec2(-s * 0.55f, s * 0.35f), Vec2(s, s), color);
        break;
    case UpgradeId::FireRate:
        for (int i = -1; i <= 1; ++i)
            graphic->drawLine(Vec2(-s, i * s * 0.55f), Vec2(s * 0.6f, i * s * 0.55f), color, 2);
        graphic->drawSolidTriangle(Vec2(s * 0.35f, s), Vec2(s, 0), Vec2(s * 0.35f, -s), color, color);
        break;
    case UpgradeId::ManaFlow:
        graphic->drawCircle(Vec2::ZERO, s * 0.8f, 0, 24, false, color, 3);
        graphic->drawSolidCircle(Vec2::ZERO, s * 0.2f, 0, 12, color);
        graphic->drawLine(Vec2(0, s * 0.25f), Vec2(0, s), color, 3);
        break;
    case UpgradeId::SpellEfficiency:
        graphic->drawCircle(Vec2::ZERO, s * 0.85f, 0, 24, false, color, 3);
        graphic->drawSolidTriangle(Vec2(-s * 0.2f, s * 0.7f), Vec2(s * 0.5f, s * 0.1f),
                                   Vec2(-s * 0.1f, -s * 0.1f), color, color);
        graphic->drawLine(Vec2(-s * 0.45f, -s * 0.55f), Vec2(s * 0.45f, -s * 0.55f), color, 3);
        break;
    case UpgradeId::Precision:
        graphic->drawCircle(Vec2::ZERO, s, 0, 24, false, color, 2);
        graphic->drawCircle(Vec2::ZERO, s * 0.55f, 0, 24, false, color, 2);
        graphic->drawSolidCircle(Vec2::ZERO, s * 0.18f, 0, 12, color);
        break;
    case UpgradeId::MultiShot:
        for (int i = -1; i <= 1; ++i)
        {
            graphic->drawLine(Vec2(-s, i * s * 0.55f), Vec2(s, i * s * 0.55f), color, 2);
            graphic->drawSolidTriangle(Vec2(s * 0.4f, i * s * 0.55f + 4),
                                       Vec2(s * 0.4f, i * s * 0.55f - 4),
                                       Vec2(s, i * s * 0.55f), color, color);
        }
        break;
    case UpgradeId::WallHealth:
        graphic->drawSolidRect(Vec2(-s, -s * 0.8f), Vec2(s, s * 0.4f), color);
        for (int i = -1; i <= 1; ++i)
            graphic->drawSolidRect(Vec2(i * s * 0.7f - 3, s * 0.3f),
                                   Vec2(i * s * 0.7f + 3, s), color);
        break;
    case UpgradeId::WallArmor:
        graphic->drawSolidTriangle(Vec2(-s, s), Vec2(s, s), Vec2(0, -s), color, color);
        graphic->drawLine(Vec2(0, s * 0.55f), Vec2(0, -s * 0.55f),
                          Color4F(0.20f, 0.24f, 0.29f, 1.0f), 2);
        break;
    default: break;
    }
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

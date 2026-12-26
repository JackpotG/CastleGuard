#include "UI/SkillHud.h"

#include "Battle/BattleArt.h"
#include "UI/BattleHudLayout.h"
#include "UI/HudBar.h"
#include "UI/NumberView.h"
#include "UI/HudFrames.h"
#include "UI/IconFrames.h"
#include "UI/IconView.h"
#include "UI/ProgressionIcons.h"
#include "UI/SkillButtonView.h"
#include "Progression/GameData.h"

#include <cmath>
#include <algorithm>

using namespace ax;

namespace
{
constexpr float SKILL_BTN_SIZE = SkillButtonView::SIZE;

// 圆环帧是白色烘焙、不着色的帧：颜色靠节点着色传给精灵，透明度走 show 的 tint。
void showRing(IconView* view, float radius, const Color4F& color)
{
    view->show(BattleArt::ringFrameFor(radius), radius, Color4F(1.0f, 1.0f, 1.0f, color.a));
    view->setColor(Color3B(static_cast<uint8_t>(color.r * 255.0f + 0.5f),
                           static_cast<uint8_t>(color.g * 255.0f + 0.5f),
                           static_cast<uint8_t>(color.b * 255.0f + 0.5f)));
}
}  // namespace

void SkillHud::init(Node* uiRoot, Node* battleRoot)
{
    // 每个技能一种符文色：烈焰橙、寒霜蓝、岩土金、雷电黄。
    const Color4F runeColors[] = {
        Color4F(0.93f, 0.47f, 0.22f, 1.0f), Color4F(0.42f, 0.78f, 0.95f, 1.0f),
        Color4F(0.86f, 0.73f, 0.35f, 1.0f), Color4F(0.92f, 0.84f, 0.32f, 1.0f),
    };
    for (int i = 0; i < SkillResources::COUNT; ++i)
    {
        auto* button = SkillButtonView::create(runeColors[i]);
        const auto& skill = GameData::getInstance().skillDefinition(static_cast<SkillId>(i));
        button->setGlyph(IconFrames::progression(ProgressionIcons::resolve(skill.icon, skill.key, "")));
        uiRoot->addChild(button, 6);
        _buttons[i] = button;
    }

    // 蓝条：纯色精灵方块，只在法力变化时才改。
    _manaBar = HudBar::create({Color4F(.13f, .13f, .19f, .95f), Color4F(.73f, .52f, .25f, .9f), 1.5f, 0.f, true});
    uiRoot->addChild(_manaBar, 5);

    _manaText = NumberView::create(NumberView::Style::WallHealth);
    _manaBar->addChild(_manaText, 3);  // 压在条的方块之上

    // 瞄准范围指示圈：瞄准时跟随手指（拖动）/鼠标（悬停），抬起或点击战场时释放
    _indicator = Node::create();
    _indicator->setVisible(false);
    _indicatorFill = IconView::create();
    _indicatorRing = IconView::create();
    _indicatorDirect = IconView::create();
    _indicatorDot = IconView::create();
    _indicator->addChild(_indicatorFill, 0);
    _indicator->addChild(_indicatorRing, 1);
    _indicator->addChild(_indicatorDirect, 2);
    _indicator->addChild(_indicatorDot, 3);
    battleRoot->addChild(_indicator, 4);  // 战场瞄准指示随世界移动
}

void SkillHud::configure(const std::vector<std::string>& iconKeys)
{
    _count = std::clamp(static_cast<int>(iconKeys.size()), 1, SkillResources::COUNT);
    for (int i = 0; i < SkillResources::COUNT; ++i)
    {
        if (i < _count && !iconKeys[i].empty())
            _buttons[i]->setGlyph(IconFrames::progression(ProgressionIcons::resolve("", iconKeys[i], "")));
        else
            _buttons[i]->setGlyph("");
        _buttons[i]->setVisible(_controlsVisible && i < _count);
    }
}
void SkillHud::layout(const Vec2& origin, const Size& visibleSize)
{
    const Rect viewport(origin, visibleSize);
    _buttonScale = battle_hud_layout::skillSlot(viewport, 0, _count).size.width * .88f / SKILL_BTN_SIZE;
    for (int i = 0; i < SkillResources::COUNT; ++i)
    {
        const auto slot = battle_hud_layout::skillSlot(viewport, i, _count);
        _buttonRects[i] = slot;
        _buttons[i]->setPosition(slot.getMidX(), slot.getMidY());
        _buttons[i]->setScale(_buttonScale);
    }
    if (_manaBar)
    {
        _manaBarRect = battle_hud_layout::meter(viewport, true);
        _manaBar->setPosition(_manaBarRect.origin);
        _manaBar->setBarSize(_manaBarRect.size);
        const float scale = battle_hud_layout::headerScale(visibleSize);
        _manaText->setScale(scale * battle_hud_layout::NUMBER_SCALE);
        _manaText->setMaxWidth(86);
        _manaText->setPosition(_manaBarRect.size.width * .5f, _manaBarRect.size.height * .5f - scale);
    }
}

void SkillHud::refresh(const SkillResources& resources, int aimingSkill,
                       const std::function<bool(int)>& isUnlocked)
{
    if (_manaBar)
    {
        // 文字和条都只在数值变化时才动；%.0f 的取整规则是“四舍六入五成双”，用 nearbyint 保持一致。
        const int mana = static_cast<int>(std::nearbyint(resources.mana()));
        const int maximum = static_cast<int>(std::nearbyint(resources.maximumMana()));
        if (mana != _manaShown || maximum != _manaMaximumShown)
        {
            _manaText->setString(StringUtils::format("%d / %d", mana, maximum));
            _manaShown = mana;
            _manaMaximumShown = maximum;
        }
        _manaBar->setFill(resources.manaFraction(), Color4F(0.18f, 0.56f, .88f, 0.98f));
    }
    for (int i = 0; i < SkillResources::COUNT; ++i)
    {
        if (!_buttons[i])
        {
            continue;
        }
        if (!isUnlocked(i))
            _buttons[i]->showLocked();
        else if (resources.cooldownRemaining(i) > 0.0f)
            _buttons[i]->showCooldown(resources.cooldownRemaining(i), resources.cooldownDuration(i));
        else
            _buttons[i]->showReady();
        // 瞄准中的按钮放大一点 = 选中态（零贴图的按钮高亮方案）
        _buttons[i]->setScale(_buttonScale * (i == aimingSkill ? 1.12f : 1.0f));
    }
}

void SkillHud::setControlsVisible(bool visible)
{
    if (_controlsVisible == visible) return;
    _controlsVisible = visible;
    if (!visible) hideHint();
    for (int i = 0; i < SkillResources::COUNT; ++i)
        _buttons[i]->setVisible(visible && i < _count);
    _manaBar->setVisible(visible);
}

int SkillHud::buttonAt(const Vec2& point) const
{
    for (int index = 0; index < _count; ++index)
        if (_buttons[index]->isVisible() && _buttonRects[index].containsPoint(point))
            return index;
    return -1;
}

void SkillHud::showHint(const std::string& message, float duration)
{
    if (duration > 0)
        _notice = message;
    else
        _aimHint = message;
    _hintTimer = duration;
}

void SkillHud::hideHint()
{
    _aimHint.clear();
    _notice.clear();
    _hintTimer = 0.0f;
}

void SkillHud::tickHint(float delta)
{
    _hintTimer = std::max(0.f, _hintTimer - delta);
}

void SkillHud::showIndicator(int skill, const Vec2& position, float radius, float directRadius)
{
    if (!_indicator)
        return;
    Color4F color;
    switch (skill)
    {
    case 0: color = Color4F(0.95f, 0.45f, 0.10f, 1.0f); break;
    case 1: color = Color4F(0.40f, 0.78f, 1.00f, 1.0f); break;
    case 3: color = Color4F(1.00f, 0.90f, 0.20f, 1.0f); break;
    default: color = Color4F(0.92f, 0.80f, 0.35f, 1.0f); break;
    }
    _indicatorFill->show(HudFrames::DISC, radius, Color4F(color.r, color.g, color.b, 0.15f));
    showRing(_indicatorRing, radius, Color4F(color.r, color.g, color.b, 0.9f));
    if (directRadius > 0.0f)
        showRing(_indicatorDirect, directRadius, Color4F(color.r, color.g, color.b, 0.95f));
    else
        _indicatorDirect->setVisible(false);
    _indicatorDot->show(HudFrames::DISC, 4.0f, Color4F(color.r, color.g, color.b, 0.9f));
    _indicator->setPosition(position);
    _indicator->setVisible(true);
}

void SkillHud::hideIndicator()
{
    if (_indicator)
        _indicator->setVisible(false);
}

Rect SkillHud::buttonRect(int slot) const
{
    return slot >= 0 && slot < _count && _buttons[slot]->isVisible() ? _buttonRects[slot] : Rect{};
}

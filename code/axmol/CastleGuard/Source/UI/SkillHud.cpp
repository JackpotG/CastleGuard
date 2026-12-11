#include "UI/SkillHud.h"

#include "Battle/BattleArt.h"
#include "UI/BattleHudLayout.h"
#include "UI/HudBar.h"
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
    _manaBar = HudBar::create({Color4F(0.08f, 0.08f, 0.12f, 0.8f), Color4F(1.0f, 1.0f, 1.0f, 0.6f), 1.0f, 2.0f});
    uiRoot->addChild(_manaBar, 5);

    _manaText = Label::createWithSystemFont("", "Arial", 12);
    _manaBar->addChild(_manaText, 3);  // 压在条的方块之上

    // 瞄准/报错提示：屏幕中部，平时隐藏
    _hint = Label::createWithSystemFont("", "Arial", 26);
    _hint->setTextColor(Color4B(255, 230, 140, 255));
    _hint->setVisible(false);
    uiRoot->addChild(_hint, 5);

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
void SkillHud::layout(const Vec2& origin, const Size& visibleSize, bool oblique)
{
    const float right = origin.x + visibleSize.width;
    const float s        = SKILL_BTN_SIZE;
    const float gap      = 8.0f;
    const float totalW   = _count * s + (_count - 1) * gap;
    const float centerX  = (origin.x + right) * 0.5f;
    const float hudCenterY = origin.y + battle_hud_layout::bandCenter(
        visibleSize, oblique);
    const float btnY = hudCenterY - s * 0.5f;
    const float startX = right - battle_hud_layout::edge(visibleSize) - totalW;
    for (int i = 0; i < SkillResources::COUNT; ++i)
    {
        if (!_buttons[i])
        {
            continue;
        }
        const float x = startX + i * (s + gap);
        _buttons[i]->setPosition(Vec2(x, btnY));
        _buttonRects[i] = Rect(x - 4.0f, btnY - 4.0f, s + 8.0f, s + 8.0f);
    }
    if (_manaBar)
    {
        const float meterW = battle_hud_layout::meterWidth(visibleSize);
        const float edge = battle_hud_layout::edge(visibleSize);
        _manaBarRect = Rect(origin.x + edge,
                            hudCenterY - battle_hud_layout::METER_GAP * 0.5f - battle_hud_layout::METER_HEIGHT,
                            meterW, battle_hud_layout::METER_HEIGHT);
        _manaBar->setPosition(_manaBarRect.origin);
        _manaBar->setBarSize(_manaBarRect.size);
        _manaText->setPosition(Vec2(meterW * .5f, battle_hud_layout::METER_HEIGHT * .5f));
    }
    if (_hint)
    {
        _hint->setPosition(Vec2(centerX, origin.y + visibleSize.height * 0.62f));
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
        _manaBar->setFill(resources.manaFraction(), Color4F(0.25f, 0.55f, 1.0f, 0.95f));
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
        _buttons[i]->setScale(i == aimingSkill ? 1.15f : 1.0f);
    }
}

void SkillHud::setControlsVisible(bool visible)
{
    _controlsVisible = visible;
    for (int i = 0; i < SkillResources::COUNT; ++i)
        _buttons[i]->setVisible(visible && i < _count);
    _manaBar->setVisible(visible);
}

int SkillHud::buttonAt(const Vec2& point) const
{
    for (int index = 0; index < _count; ++index)
        if (_buttonRects[index].containsPoint(point))
            return index;
    return -1;
}

void SkillHud::showHint(const std::string& message, float duration)
{
    _hint->setString(message);
    _hint->setVisible(true);
    _hintTimer = duration;
}

void SkillHud::hideHint()
{
    _hint->setVisible(false);
    _hintTimer = 0.0f;
}

void SkillHud::tickHint(float delta, bool aiming)
{
    if (_hintTimer <= 0.0f)
        return;
    _hintTimer -= delta;
    if (_hintTimer <= 0.0f && !aiming)
        _hint->setVisible(false);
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

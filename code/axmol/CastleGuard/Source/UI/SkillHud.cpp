#include "UI/SkillHud.h"

#include "UI/BattleHudLayout.h"

#include <cmath>

using namespace ax;

namespace
{
constexpr float SKILL_BTN_SIZE = 52.0f;
}

void SkillHud::init(Node* uiRoot, Node* battleRoot)
{
    const float s = SKILL_BTN_SIZE;
    const Color4F runeColors[] = {
        Color4F(0.93f, 0.47f, 0.22f, 1.0f), Color4F(0.42f, 0.78f, 0.95f, 1.0f),
        Color4F(0.86f, 0.73f, 0.35f, 1.0f), Color4F(0.92f, 0.84f, 0.32f, 1.0f),
    };
    for (int i = 0; i < SkillResources::COUNT; ++i)
    {
        auto btn = Node::create();
        auto bg  = DrawNode::create();
        const Vec2 c(s * 0.5f, s * 0.5f);
        const Color4F rune = runeColors[i];
        bg->drawSolidCircle(c, s * 0.45f, 0.0f, 28,
                             Color4F(0.13f, 0.19f, 0.21f, 0.86f));
        bg->drawCircle(c, s * 0.44f, 0.0f, 28, false, rune, 2.5f);
        bg->drawCircle(c, s * 0.33f, 0.0f, 28, false,
                       Color4F(rune.r, rune.g, rune.b, 0.45f), 1.0f);
        for (int mark = 0; mark < 8; ++mark)
        {
            const float angle = mark * 0.785398f;
            const Vec2 dir(cosf(angle), sinf(angle));
            bg->drawLine(c + dir * (s * 0.36f), c + dir * (s * 0.42f), rune, 2.0f);
        }
        switch (i)
        {
        case 0:  // 火球：橙红实心圆 + 三簇火苗
        {
            const Color4F fire(0.95f, 0.42f, 0.10f, 1.0f);
            bg->drawSolidCircle(c, 15.0f, 0.0f, 16, fire);
            bg->drawSolidCircle(c, 7.0f, 0.0f, 12, Color4F(1.0f, 0.85f, 0.35f, 1.0f));
            for (int k = -1; k <= 1; ++k)
            {
                bg->drawSolidTriangle(c + Vec2(k * 10.0f - 4, 14), c + Vec2(k * 10.0f + 4, 14),
                                      c + Vec2(k * 12.0f, 26), fire, fire);
            }
            break;
        }
        case 1:  // 冰冻：冰蓝圆环 + 雪花（三条交叉线）
        {
            const Color4F ice(0.40f, 0.78f, 1.0f, 1.0f);
            bg->drawCircle(c, 15.0f, 0.0f, 20, false, ice, 3.0f);
            for (int k = 0; k < 3; ++k)
            {
                const float a = k * 1.0472f;  // 60° 间隔
                Vec2 d(cosf(a) * 13.0f, sinf(a) * 13.0f);
                bg->drawLine(c - d, c + d, ice, 3.0f);
            }
            break;
        }
        case 2:  // 箭雨：三支并排向下的小箭
        {
            const Color4F gold(0.92f, 0.80f, 0.35f, 1.0f);
            for (int k = -1; k <= 1; ++k)
            {
                const float x = c.x + k * 12.0f;
                bg->drawSolidRect(Vec2(x - 1.5f, c.y - 6), Vec2(x + 1.5f, c.y + 12), gold);
                bg->drawSolidTriangle(Vec2(x - 5, c.y - 6), Vec2(x + 5, c.y - 6),
                                      Vec2(x, c.y - 16), gold, gold);
            }
            break;
        }
        default:  // 闪电：黄色锯齿闪电形
        {
            const Color4F bolt(1.0f, 0.88f, 0.20f, 1.0f);
            bg->drawSolidTriangle(c + Vec2(-4, 18), c + Vec2(10, 18), c + Vec2(2, 2), bolt, bolt);
            bg->drawSolidTriangle(c + Vec2(-8, 4), c + Vec2(4, 4), c + Vec2(-2, -16), bolt, bolt);
            break;
        }
        }
        btn->addChild(bg, 0);

        // 阵纹的锁定和冷却状态每帧重画。
        auto shade = DrawNode::create();
        btn->addChild(shade, 1);
        _cooldownShades[i] = shade;

        // 冷却剩余秒数（居中，冷却时才显示）
        auto cdLabel = Label::createWithSystemFont("", "Arial", 22);
        cdLabel->setPosition(Vec2(s * 0.5f, s * 0.5f));
        btn->addChild(cdLabel, 2);
        _cooldownLabels[i] = cdLabel;

        uiRoot->addChild(btn, 6);
        _buttons[i] = btn;
    }

    // 蓝条：DrawNode 每帧重画（两条矩形，开销可忽略）
    _manaBar = DrawNode::create();
    uiRoot->addChild(_manaBar, 5);

    // 瞄准/报错提示：屏幕中部，平时隐藏
    _hint = Label::createWithSystemFont("", "Arial", 26);
    _hint->setTextColor(Color4B(255, 230, 140, 255));
    _hint->setVisible(false);
    uiRoot->addChild(_hint, 5);

    // 瞄准范围指示圈：瞄准时跟随手指（拖动）/鼠标（悬停），抬起或点击战场时释放
    _indicator = DrawNode::create();
    _indicator->setVisible(false);
    battleRoot->addChild(_indicator, 4);  // 战场瞄准指示随世界移动
}

void SkillHud::layout(const Vec2& origin, const Size& visibleSize, bool oblique)
{
    const float right = origin.x + visibleSize.width;
    const float s        = SKILL_BTN_SIZE;
    const float gap      = 8.0f;
    const float totalW   = SkillResources::COUNT * s + (SkillResources::COUNT - 1) * gap;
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
        const float barW = _manaBarRect.size.width;
        _manaBar->clear();
        const float barH = _manaBarRect.size.height;
        _manaBar->drawSolidRect(Vec2::ZERO, Vec2(barW, barH), Color4F(0.08f, 0.08f, 0.12f, 0.8f));
        _manaBar->drawSolidRect(Vec2(2, 2),
                                Vec2(2.0f + (barW - 4.0f) * resources.manaFraction(), barH - 2.0f),
                                Color4F(0.25f, 0.55f, 1.0f, 0.95f));
        _manaBar->drawRect(Vec2::ZERO, Vec2(barW, barH), Color4F(1, 1, 1, 0.6f));
    }
    for (int i = 0; i < SkillResources::COUNT; ++i)
    {
        if (!_cooldownShades[i])
        {
            continue;
        }
        _cooldownShades[i]->clear();
        const bool unlocked = isUnlocked(i);
        if (!unlocked)
        {
            const Vec2 c(SKILL_BTN_SIZE * 0.5f, SKILL_BTN_SIZE * 0.5f);
            _cooldownShades[i]->drawSolidCircle(c, SKILL_BTN_SIZE * 0.44f, 0.0f, 28,
                                               Color4F(0.0f, 0.0f, 0.0f, 0.30f));
            const Color4F lock(0.82f, 0.86f, 0.83f, 1.0f);
            const Vec2 badge = c + Vec2(16.0f, -15.0f);
            _cooldownShades[i]->drawSolidCircle(badge, 10.0f, 0.0f, 20,
                                               Color4F(0.13f, 0.19f, 0.21f, 0.95f));
            _cooldownShades[i]->drawLine(badge + Vec2(-4.0f, 0.0f),
                                        badge + Vec2(-4.0f, 5.0f), lock, 2.0f);
            _cooldownShades[i]->drawLine(badge + Vec2(-4.0f, 5.0f),
                                        badge + Vec2(4.0f, 5.0f), lock, 2.0f);
            _cooldownShades[i]->drawLine(badge + Vec2(4.0f, 5.0f),
                                        badge + Vec2(4.0f, 0.0f), lock, 2.0f);
            _cooldownShades[i]->drawSolidRect(badge + Vec2(-6.0f, -7.0f),
                                             badge + Vec2(6.0f, 0.0f), lock);
            _cooldownShades[i]->drawSolidCircle(badge + Vec2(0.0f, -4.0f), 1.0f, 0.0f, 8,
                                               Color4F(0.17f, 0.22f, 0.23f, 1.0f));
            _cooldownLabels[i]->setString("");
        }
        else if (resources.cooldownRemaining(i) > 0.0f)
        {
            const Vec2 c(SKILL_BTN_SIZE * 0.5f, SKILL_BTN_SIZE * 0.5f);
            _cooldownShades[i]->drawSolidCircle(c, SKILL_BTN_SIZE * 0.44f, 0.0f, 28,
                                               Color4F(0.0f, 0.0f, 0.0f, 0.60f));
            const int marks = static_cast<int>(24.0f * resources.cooldownRemaining(i) /
                                               resources.cooldownDuration(i));
            for (int mark = 0; mark < marks; ++mark)
            {
                const float angle = 1.570796f - mark * 0.261799f;
                const Vec2 dir(cosf(angle), sinf(angle));
                _cooldownShades[i]->drawLine(c + dir * (SKILL_BTN_SIZE * 0.39f),
                                            c + dir * (SKILL_BTN_SIZE * 0.46f),
                                            Color4F(0.88f, 0.90f, 0.85f, 0.95f), 2.0f);
            }
            _cooldownLabels[i]->setString(StringUtils::format(
                "%d", static_cast<int>(resources.cooldownRemaining(i)) + 1));
        }
        else
        {
            _cooldownLabels[i]->setString("");
        }
        // 瞄准中的按钮放大一点 = 选中态（零贴图的按钮高亮方案）
        _buttons[i]->setScale(i == aimingSkill ? 1.15f : 1.0f);
    }
}

void SkillHud::setControlsVisible(bool visible)
{
    for (auto* button : _buttons)
        button->setVisible(visible);
    _manaBar->setVisible(visible);
}

int SkillHud::buttonAt(const Vec2& point) const
{
    for (int index = 0; index < SkillResources::COUNT; ++index)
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
    _indicator->clear();
    _indicator->drawSolidCircle(Vec2::ZERO, radius, 0.0f, 32,
                                Color4F(color.r, color.g, color.b, 0.15f));
    _indicator->drawCircle(Vec2::ZERO, radius, 0.0f, 40, false,
                           Color4F(color.r, color.g, color.b, 0.9f), 3.0f);
    if (directRadius > 0.0f)
        _indicator->drawCircle(Vec2::ZERO, directRadius, 0.0f, 24, false,
                               Color4F(color.r, color.g, color.b, 0.95f), 2.0f);
    _indicator->drawSolidCircle(Vec2::ZERO, 4.0f, 0.0f, 10,
                                Color4F(color.r, color.g, color.b, 0.9f));
    _indicator->setPosition(position);
    _indicator->setVisible(true);
}

void SkillHud::hideIndicator()
{
    if (_indicator)
        _indicator->setVisible(false);
}

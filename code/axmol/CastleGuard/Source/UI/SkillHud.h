#pragma once

#include "Battle/SkillResources.h"
#include "axmol.h"

#include <functional>
#include <string>
#include <vector>

class HudBar;
class IconView;
class SkillButtonView;

// Owns combat skill controls and their presentation; gameplay state stays with its owners.
class SkillHud
{
public:
    void init(ax::Node* uiRoot, ax::Node* battleRoot);
    void configure(const std::vector<std::string>& iconKeys);
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize, bool oblique);
    void refresh(const SkillResources& resources, int aimingSkill,
                 const std::function<bool(int)>& isUnlocked);
    void setControlsVisible(bool visible);
    int buttonAt(const ax::Vec2& point) const;
    const ax::Rect& manaRect() const { return _manaBarRect; }

    void showHint(const std::string& text, float duration);
    void hideHint();
    void tickHint(float delta, bool aiming);
    void showIndicator(int skill, const ax::Vec2& position, float radius, float directRadius);
    void hideIndicator();

private:
    int _count = SkillResources::COUNT;
    bool _controlsVisible = true;
    ax::Label* _manaText = nullptr;
    SkillButtonView* _buttons[SkillResources::COUNT] = {nullptr};
    ax::Rect _buttonRects[SkillResources::COUNT];
    HudBar* _manaBar = nullptr;
    ax::Rect _manaBarRect;
    int _manaShown = -1;
    int _manaMaximumShown = -1;
    ax::Label* _hint = nullptr;
    float _hintTimer = 0.0f;
    // 瞄准范围指示圈：填充圆盘、外圈、可选的直击圈和中心点，全是图集精灵。
    ax::Node* _indicator = nullptr;
    IconView* _indicatorFill = nullptr;
    IconView* _indicatorRing = nullptr;
    IconView* _indicatorDirect = nullptr;
    IconView* _indicatorDot = nullptr;
};

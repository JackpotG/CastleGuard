#pragma once

#include "UI/HudArt.h"
#include "axmol.h"

#include <string>

class IconView;

// 一个技能按钮的外观：底盘、符文阵纹环、技能图标，以及锁定 / 冷却状态（遮罩、24 道倒计时刻度、剩余秒数）。
// 全部是图集精灵，状态没变时调用状态方法什么也不做，所以每帧刷新不产生绘制开销。
// 节点锚点在按钮中心，选中时围绕同一中心缩放。点击判定和玩法状态不归它管。
class SkillButtonView : public ax::Node
{
public:
    static constexpr float SIZE = HudArt::SKILL_BUTTON_SIZE;
    static constexpr int TICK_COUNT = 24;

    static SkillButtonView* create(const ax::Color4F& runeColor);

    // 技能图标帧；空串表示没有图标。
    void setGlyph(const std::string& frame);
    void showReady();
    void showLocked();
    // remaining 是剩余冷却秒数，duration 是总冷却时长；刻度数随剩余比例减少。
    void showCooldown(float remaining, float duration);

private:
    enum class Mode { Unset, Ready, Locked, Cooldown };

    bool init(const ax::Color4F& runeColor);
    void enter(Mode mode);

    IconView* _glyph = nullptr;
    ax::Sprite* _rune = nullptr;
    IconView* _shade = nullptr;
    IconView* _lockBadge = nullptr;
    IconView* _ticks[TICK_COUNT] = {};
    ax::Label* _seconds = nullptr;
    Mode _mode = Mode::Unset;
    int _marks = -1;
    int _secondsShown = -1;
    std::string _glyphFrame;
};

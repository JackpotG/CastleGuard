#pragma once

#include "axmol.h"

#include <string>

class PanelArt;

// 关卡开始前的横幅：展示关卡名与所在章节，为战场定下气氛；这一关带战场规则时再写明规则。
// 横幅出现时整个战场略微压暗，淡出后回到正常亮度。战斗中，带规则的关在屏幕顶部保留一行提示。
// 只负责显示文字和淡出计时；关卡叫什么、有什么规则由场景传入。
class LevelBriefingView
{
public:
    static constexpr float BANNER_SECONDS = 3.0f;

    struct Briefing
    {
        std::string chapterName;  // 可空，例如“第一章 · 城下试炼”
        std::string levelName;    // 例如“第 1 关 · 城下试探”
        std::string ruleName;     // 没有战场规则时为空
        std::string ruleSummary;
        std::string note;

        bool empty() const { return levelName.empty() && ruleName.empty(); }
    };

    void init(ax::Scene* scene);
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize);
    // 空的 briefing 等同于 hide()。
    void show(const Briefing& briefing);
    void hide();
    void tick(float delta);
    // 战斗中的一行提示；空串隐藏。
    void setStatus(const std::string& line);
    bool bannerVisible() const { return _bannerTimer > 0.0f; }

private:
    void relayout();

    ax::Node* _layer = nullptr;
    PanelArt* _dim = nullptr;
    PanelArt* _bannerBack = nullptr;
    ax::Label* _chapterTitle = nullptr;
    ax::Label* _levelTitle = nullptr;
    ax::Label* _ruleTitle = nullptr;
    ax::Label* _ruleSummary = nullptr;
    ax::Label* _note = nullptr;
    ax::Node* _statusPanel = nullptr;
    ax::Label* _status = nullptr;
    ax::Vec2 _origin;
    ax::Size _visibleSize;
    float _bannerTimer = 0.0f;
    std::string _statusShown;
};

#pragma once

#include "axmol.h"

#include <string>

class PanelArt;

// 一关的战场规则与挑战目标的展示：开战前的横幅，以及战斗中的一行状态。
// 只负责显示文字和淡出计时；规则是什么、挑战进度多少由场景传入。
class LevelBriefingView
{
public:
    static constexpr float BANNER_SECONDS = 4.0f;

    struct Briefing
    {
        std::string ruleName;
        std::string ruleSummary;
        std::string challengeName;
        std::string challengeSummary;

        bool empty() const { return ruleName.empty() && challengeName.empty(); }
    };

    void init(ax::Scene* scene);
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize);
    // 空的 briefing 等同于 hide()。
    void show(const Briefing& briefing);
    void hide();
    void tick(float delta);
    // 战斗中的一行状态；空串隐藏。failed 为真时变灰，表示该挑战已无法达成。
    void setStatus(const std::string& line, bool failed);
    bool bannerVisible() const { return _bannerTimer > 0.0f; }

private:
    void relayout();

    ax::Node* _layer = nullptr;
    PanelArt* _bannerBack = nullptr;
    ax::Label* _ruleTitle = nullptr;
    ax::Label* _ruleSummary = nullptr;
    ax::Label* _challengeTitle = nullptr;
    ax::Label* _challengeSummary = nullptr;
    ax::Label* _status = nullptr;
    ax::Vec2 _origin;
    ax::Size _visibleSize;
    float _bannerTimer = 0.0f;
    std::string _statusShown;
    bool _statusFailed = false;
};

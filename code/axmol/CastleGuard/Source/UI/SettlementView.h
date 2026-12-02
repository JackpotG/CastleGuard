#pragma once

#include "Progression/EconomyModel.h"
#include "axmol.h"

#include <array>
#include <string>

class SettlementView
{
public:
    enum class Mode { Core, Campaign, Endless };
    enum class Action { None, Claim, Next, Restart, Home };

    struct Presentation
    {
        SettlementSummary result;
        Mode mode = Mode::Campaign;
        bool victory = false;
        bool pendingReward = false;
        bool hasNextStage = false;
        int completedWaves = 0;
        int totalCoins = 0;
        int totalCrystals = 0;
        std::string rewardName;
    };

    void init(ax::Scene* scene);
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize);
    void present(const Presentation& presentation);
    void hide();
    void blockForPreview();
    bool isVisible() const { return _visible; }
    const char* restartText() const;
    Action actionAt(const ax::Vec2& point) const;

private:
    ax::Node* _layer = nullptr;
    ax::DrawNode* _backdrop = nullptr;
    ax::DrawNode* _panel = nullptr;
    ax::DrawNode* _art = nullptr;
    std::array<ax::Label*, 3> _values{};
    ax::Node* _restartButton = nullptr;
    ax::Label* _restartLabel = nullptr;
    ax::Node* _claimButton = nullptr;
    ax::Node* _nextButton = nullptr;
    ax::Label* _nextLabel = nullptr;
    ax::Node* _homeButton = nullptr;
    ax::Label* _homeLabel = nullptr;
    ax::Label* _title = nullptr;
    ax::Label* _rewards = nullptr;
    ax::Label* _totals = nullptr;
    ax::Rect _restartRect;
    ax::Rect _claimRect;
    ax::Rect _homeRect;
    ax::Rect _nextRect;
    Mode _mode = Mode::Campaign;
    bool _victory = false;
    bool _hasNextStage = false;
    bool _visible = false;
};

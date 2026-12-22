#pragma once


#include "Progression/EconomyModel.h"
#include "axmol.h"

#include <array>
#include <string>

class PanelArt;

class IconView;

class SettlementView
{
public:
    enum class Mode { Core, Campaign, Endless };
    enum class Action { None, Next, Restart, Home };

    struct Presentation
    {
        SettlementSummary result;
        Mode mode = Mode::Campaign;
        bool victory = false;
        bool hasNextStage = false;
        int completedWaves = 0;
        int totalCoins = 0;
        int totalCrystals = 0;
        std::string rewardName;
        // 关卡专属挑战的结果；没有挑战时 text 为空，不显示。挑战是可选目标，不影响通关。
        std::string challengeText;
        bool challengeMet = false;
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
    PanelArt* _backdrop = nullptr;
    PanelArt* _panel = nullptr;
    std::array<IconView*, 3> _icons{};  // 击杀、金币、水晶
    std::array<ax::Label*, 3> _captions{};
    std::array<ax::Label*, 3> _values{};
    ax::Node* _restartButton = nullptr;
    ax::Label* _restartLabel = nullptr;
    ax::Node* _nextButton = nullptr;
    ax::Label* _nextLabel = nullptr;
    ax::Node* _homeButton = nullptr;
    ax::Label* _homeLabel = nullptr;
    ax::Label* _title = nullptr;
    ax::Label* _rewards = nullptr;
    ax::Label* _totals = nullptr;
    ax::Label* _challenge = nullptr;
    ax::Rect _restartRect;
    ax::Rect _homeRect;
    ax::Rect _nextRect;
    Mode _mode = Mode::Campaign;
    bool _visible = false;
};

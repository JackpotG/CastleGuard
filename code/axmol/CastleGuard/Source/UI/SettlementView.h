#pragma once


#include "Campaign/StarRating.h"
#include "Progression/EconomyModel.h"
#include "axmol.h"

#include <array>
#include <string>
#include <vector>

class PanelArt;
class IconView;
class StarRowView;
class CodexRowView;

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
        std::string watchSummary;
        std::vector<StarSlot> stars;  // 本局的评级，由结算已提交的结果算出，失败局为空
        bool animate = true;          // 从战报等处再次打开时为假，直接是终态
    };

    void init(ax::Scene* scene);
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize);
    void present(const Presentation& presentation);
    void hide();
    void blockForPreview();
    bool isVisible() const { return _visible; }
    ax::Rect homeRect() const { return _homeRect; }
    const char* restartText() const;
    Action actionAt(const ax::Vec2& point) const;
    // 每帧推进星落位动画。
    void update(float dt);
    // 跳到动画终态，返回此前是否还在演。点任意空白处和按钮前都可以调用，不改变结算结果。
    bool skipReveal();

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
    StarRowView* _stars = nullptr;
    CodexRowView* _codex = nullptr;
    ax::Rect _restartRect;
    ax::Rect _homeRect;
    ax::Rect _nextRect;
    Mode _mode = Mode::Campaign;
    bool _visible = false;
};

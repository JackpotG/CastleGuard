#pragma once
#include "UI/GuideSpot.h"
#include "UI/UpgradeVisuals.h"


#include "Progression/GameData.h"
#include "UI/TreeConnectionRouter.h"
#include "axmol.h"
#include "ui/CocosGUI.h"

#include <array>
#include <functional>
#include <utility>
#include <vector>

class PanelArt;

class IconView;
class UpgradeDetailPanel;

// 局外成长界面：只负责把 GameData 的配置/状态映射成可滚动 UI。
// 购买、扣款、存档都仍由 GameData 完成。
class UpgradePanel : public ax::Node
{
public:
    CREATE_FUNC(UpgradePanel);

    enum class Section
    {
        All,
        Attributes,
        Research,
        Defense,
    };

    bool init() override;
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize);
    void open();
    GuideSpot spot(GuideTarget target) const;
    void openAt(Section section);
    void setStartRunCallback(std::function<void()> callback) { _startRunCallback = std::move(callback); }
    void setStartButtonText(const std::string& text) { _startButton->setTitleText(text); }
    void setCloseCallback(std::function<void()> callback) { _closeCallback = std::move(callback); }
    void setPurchaseCallback(std::function<void()> callback) { _purchaseCallback = std::move(callback); }

private:
    using NodeState = UpgradeVisuals::NodeState;

    struct TreeNodeView
    {
        int id          = 0;
        bool skill      = false;
        PanelArt* graphic  = nullptr;
        PanelArt* icon     = nullptr;  // 圆形底
        IconView* glyph        = nullptr;  // 图标精灵，挂在 icon 上
        IconView* rim          = nullptr;  // 圆框覆盖裁切后的图案
        IconView* status       = nullptr;  // 右上角锁定／完成／可升级角标，挂在 graphic 上
        ax::ui::Text* title    = nullptr;
        ax::ui::Text* level    = nullptr;
        ax::ui::Button* target = nullptr;
    };

    void switchSection(Section section);
    void rebuildTree(float contentWidth);
    void layoutTreeViewport();
    bool isBlankPoint(const ax::Vec2& worldPoint) const;
    TreeNodeView createTreeNode(int id, bool skill, const ax::Vec2& position);
    void refresh();
    void refreshUpgradeNode(TreeNodeView& node);
    void refreshSkillNode(TreeNodeView& node);
    void drawNode(TreeNodeView& node, NodeState state, bool affordable = true);
    void selectNode(int id, bool skill);
    void showResult(const PurchaseResult& result);

    PanelArt* _backdrop       = nullptr;
    PanelArt* _panel          = nullptr;
    ax::ui::Text* _title          = nullptr;
    UpgradeDetailPanel* _details = nullptr;
    std::array<ax::ui::Button*, 3> _tabs{};
    std::array<PanelArt*, 3> _tabArt{};
    std::array<ax::ui::Text*, 2> _wallet{};
    std::array<IconView*, 2> _walletIcons{};
    ax::ui::Text* _feedback       = nullptr;
    ax::ui::ScrollView* _scroll   = nullptr;
    ax::ui::Layout* _tree        = nullptr;
    ax::ui::Button* _closeButton  = nullptr;
    ax::ui::Button* _startButton  = nullptr;
    PanelArt* _startButtonBg  = nullptr;
    ax::Touch* _dismissTouch = nullptr;
    struct ConnectionCache
    {
        std::vector<float> geometry;
        std::vector<TreeConnections::Route> routes;
    };
    struct TreeTrackView
    {
        PanelArt* connector = nullptr;
        ax::ui::Text* heading = nullptr;
        float top = 0, bottom = 0;
        std::vector<TreeNodeView> nodes;
        ConnectionCache connections;
    };
    std::vector<TreeTrackView> _tracks;
    std::function<void()> _startRunCallback;
    std::function<void()> _closeCallback;
    std::function<void()> _purchaseCallback;
    Section _section = Section::All;
    bool _overview = true;
    ax::Vec2 _lastOrigin;
    ax::Size _lastVisibleSize;
    ax::Vec2 _treeOrigin;
    float _treeTop = 0;
};

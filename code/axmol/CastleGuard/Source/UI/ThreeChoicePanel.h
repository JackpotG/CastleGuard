#pragma once

#include "axmol.h"
#include "ui/CocosGUI.h"

#include <array>
#include <functional>
#include <string>
#include <utility>

class Epigraph;
class PanelArt;

class IconView;

enum class ChoiceIcon { None, Coins, Crystals, Supplies, WallKit, ManaCharm };

struct ThreeChoiceCard
{
    std::string title;
    std::string description;
    std::string detail;
    ax::Color4B accent = ax::Color4B::WHITE;
    ChoiceIcon icon = ChoiceIcon::None;
    std::string lore;
};

// 通用三选一展示层：只负责卡片和点击回传，不持有任何玩法状态。
class ThreeChoicePanel : public ax::Node
{
public:
    static constexpr size_t CHOICE_COUNT = 3;

    CREATE_FUNC(ThreeChoicePanel);

    bool init() override;
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize);
    void open(const std::string& title, const std::string& subtitle,
              const std::array<ThreeChoiceCard, CHOICE_COUNT>& cards,
              bool iconLayout = false);
    ax::Rect choicesRect() const { return _choices; }
    void setChoiceCallback(std::function<void(size_t)> callback)
    {
        _choiceCallback = std::move(callback);
    }

private:
    struct ChoiceView
    {
        PanelArt* background  = nullptr;
        IconView* icon            = nullptr;
        ax::ui::Text* title       = nullptr;
        ax::ui::Text* description = nullptr;
        ax::ui::Text* detail      = nullptr;
        Epigraph* lore           = nullptr;
        ax::ui::Button* button    = nullptr;
        PanelArt* buttonBg    = nullptr;
    };

    PanelArt* _backdrop = nullptr;
    PanelArt* _panel    = nullptr;
    ax::ui::Text* _title    = nullptr;
    ax::ui::Text* _subtitle = nullptr;
    std::array<ChoiceView, CHOICE_COUNT> _views;
    std::array<ThreeChoiceCard, CHOICE_COUNT> _cards;
    std::function<void(size_t)> _choiceCallback;
    ax::Rect _choices;
    bool _iconLayout = false;
    ax::Vec2 _lastOrigin       = ax::Vec2::ZERO;
    ax::Size _lastVisibleSize  = ax::Size::ZERO;
};

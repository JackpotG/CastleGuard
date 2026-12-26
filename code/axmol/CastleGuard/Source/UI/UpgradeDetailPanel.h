#pragma once

#include "Progression/ProgressionTypes.h"
#include "axmol.h"
#include "ui/CocosGUI.h"

#include <functional>

class Epigraph;
class PanelArt;

class IconView;

struct DetailContent
{
    std::string title, lore;
    std::string description, current, next;
    std::vector<std::pair<bool, std::string>> requirements;
    std::string action;
    Currency currency = Currency::Coins;
    int cost = 0;
    bool ready = false;
    bool complete = false;

    void addRequirement(bool met, const std::string& text)
    {
        requirements.emplace_back(met, text);
    }
};

// 工坊和钟楼共用检查、对比和购买区域。价格与实际扣款交给对应的成长规则。

class UpgradeDetailPanel : public ax::Node
{
public:
    CREATE_FUNC(UpgradeDetailPanel);
    bool init() override;
    void layout(const ax::Vec2& position, float width, float maxHeight);
    void clearSelection();
    void select(int id, bool skill);
    bool isSelected(int id, bool skill) const;
    void refresh();
    void present(const DetailContent& content, int balance, const std::string& icon,
                 std::function<void()> purchase);
    void setPurchaseCallback(std::function<void(const PurchaseResult&)> callback);

private:
    void purchase();
    void render(const DetailContent& content, int balance, const std::string& icon);
    std::function<void()> _externalPurchase;
    ax::Node* _loadout = nullptr;
    void layoutContent(float width);
    int _id = -1;
    bool _skill = false;
    float _width = 0;
    float _maxHeight = 0;
    PanelArt* _frame = nullptr;
    ax::ui::ScrollView* _content = nullptr;
    ax::Label* _title = nullptr;
    Epigraph* _lore = nullptr;
    ax::Label* _description = nullptr;
    ax::Label* _current = nullptr;
    ax::Label* _next = nullptr;
    ax::Node* _requirements = nullptr;
    PanelArt* _contentArt = nullptr;
    IconView* _costIcon = nullptr;
    ax::Label* _cost = nullptr;
    ax::ui::Button* _purchaseButton = nullptr;
    PanelArt* _buttonArt = nullptr;
    IconView* _buttonStatus = nullptr;
    std::function<void(const PurchaseResult&)> _purchaseCallback;
};

#pragma once


#include "Progression/ProgressionTypes.h"
#include "axmol.h"
#include "ui/CocosGUI.h"

#include <functional>

class PanelArt;

class IconView;

// 选中节点的检查与购买区域；只消费 GameData 的规则和数据。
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
    void setPurchaseCallback(std::function<void(const PurchaseResult&)> callback);

private:
    void purchase();
    ax::Node* _loadout = nullptr;
    void layoutContent(float width);
    int _id = -1;
    bool _skill = false;
    float _width = 0;
    float _maxHeight = 0;
    PanelArt* _frame = nullptr;
    ax::ui::ScrollView* _content = nullptr;
    ax::ui::Text* _title = nullptr;
    ax::ui::Text* _description = nullptr;
    ax::ui::Text* _current = nullptr;
    ax::ui::Text* _next = nullptr;
    ax::Node* _requirements = nullptr;
    PanelArt* _contentArt = nullptr;
    IconView* _costIcon = nullptr;
    ax::ui::Text* _cost = nullptr;
    ax::ui::Button* _purchaseButton = nullptr;
    PanelArt* _buttonArt = nullptr;
    IconView* _buttonStatus = nullptr;
    std::function<void(const PurchaseResult&)> _purchaseCallback;
};

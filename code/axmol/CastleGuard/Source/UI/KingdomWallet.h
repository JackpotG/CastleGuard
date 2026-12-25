#pragma once

#include "axmol.h"

#include <array>

// 城内工具栏与战斗界面共用数值组件。母节点只接收最终的显示金额。
class KingdomWallet final : public ax::Node
{
public:
    CREATE_FUNC(KingdomWallet);
    void layout(const std::array<ax::Rect, 2>& slots);
    void setAmounts(long long gold, int crystals);
    ax::Vec2 goldTarget() const;

private:
    bool init() override;
    struct Counter
    {
        ax::Node* root;
        ax::Label* text;
    };
    std::array<Counter, 2> _counters{};
};

#pragma once

#include "axmol.h"

#include <array>

struct BossHealthSummary
{
    int count = 0;
    float current = 0.0f;
    float maximum = 0.0f;
};

class CombatHud
{
public:
    void init(ax::Scene* scene);
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize, bool oblique,
                const std::array<ax::Rect, 2>& supplyRects);
    void refresh(bool visible, int wallHealth, int wallMaximum, const BossHealthSummary& boss);
    bool containsPoint(const ax::Vec2& point, const ax::Rect& manaBar) const;
    const ax::Rect& wallMeterRect() const { return _wallMeterRect; }

private:
    ax::DrawNode* _wallBar = nullptr;
    ax::Label* _wallLabel = nullptr;
    ax::DrawNode* _bossBar = nullptr;
    ax::Label* _bossLabel = nullptr;
    ax::Rect _wallRect;
    ax::Rect _bossRect;
    ax::Rect _coinRect;
    ax::Rect _crystalRect;
    ax::Rect _wallMeterRect;
};

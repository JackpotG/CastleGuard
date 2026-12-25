#pragma once

#include "axmol.h"

#include <array>

class HudBar;
class NumberView;

struct BossHealthSummary
{
    int count = 0;
    float current = 0.0f;
    float maximum = 0.0f;
    const char* name = "首领";  // 手记目录中的常量
};

class CombatHud
{
public:
    void init(ax::Scene* scene);
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize,
                const std::array<ax::Rect, 2>& supplyRects);
    void setStage(const std::string& title);
    void setWave(int index, int total);
    void refresh(bool visible, int wallHealth, int wallMaximum, const BossHealthSummary& boss);
    bool containsPoint(const ax::Vec2& point, const ax::Rect& manaBar) const;
    const ax::Rect& wallMeterRect() const { return _wallMeterRect; }

private:
    ax::Node* _header = nullptr;
    ax::Label* _stage = nullptr;
    ax::DrawNode* _waves = nullptr;
    ax::Rect _stageRect, _crestRect;
    int _wave = -1, _waveCount = -1;
    HudBar* _wallBar = nullptr;
    NumberView* _wallLabel = nullptr;
    int _wallHealthShown = -1;
    int _wallMaximumShown = -1;
    HudBar* _bossBar = nullptr;
    ax::Label* _bossLabel = nullptr;
    std::string _bossNameShown;
    int _bossCountShown = -1;
    int _bossCurrentShown = -1;
    int _bossMaximumShown = -1;
    ax::Rect _wallRect;
    ax::Rect _coinRect;
    ax::Rect _crystalRect;
    ax::Rect _wallMeterRect;
};

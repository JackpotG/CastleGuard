#pragma once

#ifndef CG_DEBUG_TOOLS
#define CG_DEBUG_TOOLS 1
#endif

#if CG_DEBUG_TOOLS

class CastleDefenseView;
class WallFacilityView;

// 开发者工具里的「展台」页：一键摆出城墙上的全部设施、调出各级熔岩，用来逐个检查样式。
// 只改画面，不改战斗规则（魔法塔不会开火，熔岩不会伤敌）。设施放了什么由 WallFacilityView 保存，
// 熔岩画多宽由 CastleDefenseView 保存；这里只负责 ImGui 的按钮和选择，以及“熔岩选了哪一档”。
class FacilityShowcasePanel
{
public:
    // 两个视图都由场景持有，必须比本面板活得久。
    void bind(WallFacilityView* facilities, CastleDefenseView* defense);

    // 在 ImGui 的一页里调用。
    void draw();

private:
    void showAll();
    void restoreGame();
    void clearAll();
    void drawSlots();
    void drawLava();
    void setLava(float width);

    WallFacilityView* _facilities = nullptr;
    CastleDefenseView* _defense = nullptr;
    float _lavaWidth = -1.0f;  // 负数：熔岩跟随游戏
};

#endif

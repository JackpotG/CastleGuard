#pragma once


#include "axmol.h"
#include "ui/CocosGUI.h"

#include <functional>
#include <utility>

class PanelArt;

enum class ModeHomeKind
{
    Campaign,
    Roguelike,
};

class CityBuildingView;
class CityGroundView;

// 两个模式各持有一个主页实例；闯关城内属于共享世界，肉鸽主页保持屏幕面板。
class ModeHomePanel : public ax::Node
{
public:
    static ModeHomePanel* create(ModeHomeKind kind);

    bool initWithKind(ModeHomeKind kind);
    static float cityPanDistance(const ax::Size& visibleSize);
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize);
    void open();
    bool handleCityTouch(const ax::Vec2& screenPoint);
    void setStartCallback(std::function<void()> callback) { _startCallback = std::move(callback); }
    void setWorkshopCallback(std::function<void()> callback) { _workshopCallback = std::move(callback); }

private:
    void refresh();
    void layoutCity(const ax::Vec2& origin, const ax::Size& visibleSize);

    ModeHomeKind _kind = ModeHomeKind::Campaign;
    PanelArt* _backdrop       = nullptr;
    PanelArt* _accent         = nullptr;
    ax::ui::Text* _eyebrow        = nullptr;
    ax::ui::Text* _title          = nullptr;
    ax::ui::Text* _subtitle       = nullptr;
    ax::ui::Text* _wallet         = nullptr;
    ax::ui::Text* _progress       = nullptr;
    ax::ui::Text* _combatSnapshot = nullptr;
    ax::ui::Button* _startButton  = nullptr;
    PanelArt* _startButtonBg  = nullptr;
    ax::ui::Button* _workshopButton = nullptr;
    PanelArt* _workshopButtonBg = nullptr;
    CityGroundView* _ground = nullptr;  // 闯关主城的地面（底色、道路、广场、树）
    ax::Rect _wallHitRect;
    CityBuildingView* _workshopFacility = nullptr;
    CityBuildingView* _cottage = nullptr;
    CityBuildingView* _townShop = nullptr;
    std::function<void()> _startCallback;
    std::function<void()> _workshopCallback;
};

#pragma once


#include "axmol.h"

class PanelArt;

class BattleSettingsPanel
{
public:
    enum class Action { None, Continue, City, Restart };

    void init(ax::Scene* scene);
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize);
    void show();
    void hide();
    bool isVisible() const { return _visible; }
    void setButtonVisible(bool visible);
    void setHomeName(const char* name);  // “返回××”按钮的去处，由当前玩法档案决定
    bool buttonContains(const ax::Vec2& point) const { return _buttonRect.containsPoint(point); }
    Action actionAt(const ax::Vec2& point) const;

private:
    ax::Node* _button = nullptr;
    ax::Node* _panel = nullptr;
    PanelArt* _art = nullptr;
    ax::Label* _title = nullptr;
    ax::Label* _music = nullptr;
    ax::Label* _effects = nullptr;
    ax::Label* _continue = nullptr;
    ax::Label* _city = nullptr;
    ax::Label* _restart = nullptr;
    ax::Rect _buttonRect;
    ax::Rect _continueRect;
    ax::Rect _cityRect;
    ax::Rect _restartRect;
    bool _visible = false;
};

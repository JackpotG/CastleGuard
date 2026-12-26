#pragma once
#include "UI/GuideSpot.h"
#include <functional>

class PanelArt;

class GuideOverlay final : public ax::Node
{
public:
    CREATE_FUNC(GuideOverlay);
    enum class Action { Skip, SkipAll, Acknowledge };
    void bind(std::function<void(Action)> callback) { _callback = std::move(callback); }
    void show(const GuideProgress& progress, ax::Rect area, ax::Rect viewport, float dt);
    void hide();
    bool stopsTime() const { return isVisible() && _field; }

private:
    bool init() override;
    bool consume(ax::Touch* touch);
    void layout(const GuideProgress& progress);
    void animate(float dt);
    PanelArt* _mask = nullptr;
    ax::Label *_title = nullptr, *_body = nullptr, *_skip = nullptr, *_skipAll = nullptr;
    ax::Sprite *_hand = nullptr, *_wave = nullptr;
    ax::Rect _area, _screen, _skipRect, _allRect;
    GuideTarget _target = GuideTarget::None;
    bool _readOnly = false, _field = false;
    float _elapsed = 0;
    std::function<void(Action)> _callback;
};

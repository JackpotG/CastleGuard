#pragma once

#include "UI/GuideOverlay.h"

class PlayerSaveStorage;

// 课间边界和持久化由此处处理，目标是否已达成由各玩法/面板反馈。
class GuideDirector
{
public:
    void init(ax::Scene* scene, PlayerSaveStorage& storage, bool veteran);
    int completedLessons() const { return _progress.saved(); }
    void reset(int completed = 0);
    void enterCity(int cleared);
    void launch(bool manual);
    void settlement(int cleared, bool victory);
    void offer();
    void battle(int cleared, bool canCast, bool machine, bool miracle, bool automatic);
    void accept(GuideTarget target);
    GuideTarget target() const { return _progress.target(); }
    // 手记教学是否正在进行：此时手记里的持盾兵要按完整记录演示。
    bool teachingArchive() const { return _progress.active() && _progress.lesson() == Lesson::Archive; }
    bool awaitingBattle() const { return _waiting; }
    bool visible() const { return _overlay->isVisible(); }
    bool stopsTime() const { return _overlay->stopsTime(); }
    void display(GuideSpot spot, const ax::Rect& viewport, float dt);
    void hide() { _overlay->hide(); }
    void interrupt();

private:
    void save();
    GuideProgress _progress;
    PlayerSaveStorage* _storage = nullptr;
    GuideOverlay* _overlay = nullptr;
    int _saved = -1;
    bool _waiting = false;
};

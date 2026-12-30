#include "Scene/GuideDirector.h"
#include "Progression/PlayerSaveStore.h"

namespace
{
constexpr const char* KEY = "cg.guide.firstWatch.v1";
}

void GuideDirector::init(ax::Scene* scene, PlayerSaveStorage& storage, bool veteran)
{
    _storage = &storage;
    _saved = storage.read(KEY, -1);
    _progress.restore(_saved, veteran);
    save();
    _overlay = GuideOverlay::create();
    scene->addChild(_overlay, 120);
    _overlay->bind([this](GuideOverlay::Action action) {
        if (action == GuideOverlay::Action::Acknowledge) accept(target());
        else
        {
            _progress.skip(action == GuideOverlay::Action::SkipAll);
            _waiting = false;
            hide();
            save();
        }
    });
}

void GuideDirector::save()
{
    if (_saved == _progress.saved()) return;
    _saved = _progress.saved();
    _storage->write(KEY, _saved);
    _storage->flush();
    AXLOGI("[FirstWatch] completed mask={}", _saved);
}

void GuideDirector::interrupt()
{
    _waiting = false;
    _progress.interrupt();
    hide();
}

void GuideDirector::reset(int completed)
{
    interrupt();
    _progress.restore(completed, false);
    save();
}

void GuideDirector::enterCity(int cleared)
{
    if (target() == GuideTarget::Home)
    {
        accept(GuideTarget::Home);
        return;
    }
    interrupt();
    _progress.start(_progress.cityLesson(cleared));
}

void GuideDirector::launch(bool manual)
{
    _waiting = manual && _progress.saved() != GuideProgress::all;
    _progress.interrupt();
    hide();
}

void GuideDirector::settlement(int cleared, bool victory)
{
    interrupt();
    if (victory) _progress.start(_progress.cityLesson(cleared), true);
}

void GuideDirector::offer()
{
    interrupt();
    _progress.start(Lesson::Choices);
}

void GuideDirector::battle(int cleared, bool canCast, bool machine, bool miracle, bool automatic)
{
    _waiting = false;
    _progress.start(_progress.battleLesson(cleared, canCast, machine, miracle, automatic));
}

void GuideDirector::accept(GuideTarget result)
{
    if (result == GuideTarget::None || result != target()) return;
    _progress.accept(result);
    hide();
    save();
}

void GuideDirector::display(GuideSpot spot, const ax::Rect& viewport, float dt)
{
    if (spot.reached) return accept(target());
    const auto& area = spot.area;
    if (area.size.width <= 0 || area.size.height <= 0 ||
        !viewport.containsPoint(area.origin) || !viewport.containsPoint(area.origin + area.size))
    {
        // 旧表缺节点或布局放不下时应释放触摸，避免透明屏障锁死界面。
        AXLOGW("[FirstWatch] unavailable target={}", int(target()));
        return interrupt();
    }
    _overlay->show(_progress, area, viewport, dt);
}

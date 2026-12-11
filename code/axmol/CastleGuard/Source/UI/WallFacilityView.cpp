#include "UI/WallFacilityView.h"

#include "Scene/WallFacilityArt.h"
#include "UI/FlameView.h"
#include "UI/IconView.h"

using namespace ax;
using wall_facility::Kind;
using wall_facility::Slot;

WallFacilityView* WallFacilityView::create()
{
    auto* view = new WallFacilityView();
    if (view->init())
    {
        view->autorelease();
        return view;
    }
    delete view;
    return nullptr;
}

bool WallFacilityView::init()
{
    if (!Node::init()) return false;
    for (int i = 0; i < wall_facility::SLOT_COUNT; ++i)
    {
        auto& mount = _mounts[static_cast<size_t>(i)];
        mount.icon = IconView::create();
        mount.icon->setVisible(false);
        addChild(mount.icon, 0);
        mount.flame = FlameView::create();
        mount.flame->setVisible(false);
        addChild(mount.flame, 1);
    }
    return true;
}

void WallFacilityView::layout(const Rect& viewport, float wallTop)
{
    _viewport = viewport;
    _wallTop = wallTop;
    _laidOut = true;
    for (int i = 0; i < wall_facility::SLOT_COUNT; ++i)
        refresh(wall_facility::slotAt(i));
}

bool WallFacilityView::place(Slot slot, Kind kind)
{
    if (!wall_facility::allows(slot, kind)) return false;
    _mounts[static_cast<size_t>(slot)].kind = kind;
    refresh(slot);
    return true;
}

Kind WallFacilityView::kindAt(Slot slot) const
{
    return _mounts[static_cast<size_t>(slot)].kind;
}

Vec2 WallFacilityView::pointOn(Slot slot, Kind kind, const Vec2& designOffset) const
{
    const float scale = wall_facility::fitScale(slot, kind, _viewport, _wallTop);
    return wall_facility::anchor(slot, _viewport, _wallTop) + designOffset * scale;
}

void WallFacilityView::refresh(Slot slot)
{
    auto& mount = _mounts[static_cast<size_t>(slot)];
    const auto& spec = wall_facility_art::spec(mount.kind);
    if (!_laidOut || mount.kind == Kind::None || !spec.frame)
    {
        mount.icon->setVisible(false);
        mount.flame->setVisible(false);
        return;
    }
    const Vec2 base = wall_facility::anchor(slot, _viewport, _wallTop);
    const float scale = wall_facility::fitScale(slot, mount.kind, _viewport, _wallTop);
    mount.icon->show(spec.frame);
    mount.icon->setPosition(base);
    mount.icon->setScale(scale);
    mount.flame->setVisible(spec.flame);
    if (spec.flame)
    {
        mount.flame->setPosition(base + spec.flameOffset * scale);
        mount.flame->setFlameScale(scale);
    }
}

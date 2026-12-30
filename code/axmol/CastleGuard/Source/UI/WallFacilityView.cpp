#include "UI/WallFacilityView.h"

#include "Scene/WallFacilityArt.h"
#include "Scene/KingdomLayout.h"
#include "UI/KingdomArt.h"
#include "UI/FlameView.h"
#include "UI/IconView.h"

using namespace ax;
using wall_facility::Kind;
using wall_facility::Slot;

WallFacilityView* WallFacilityView::create(bool illustrated)
{
    auto* view = new WallFacilityView();
    view->_illustrated = illustrated;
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
        if (_illustrated)
        {
            mount.plate = Node::create();
            addChild(mount.plate);
            if (wall_facility::info(wall_facility::slotAt(i)).place == wall_facility::Place::Parapet)
                KingdomArt::place(mount.plate, "block", 0, 7, -1);
            mount.art = Sprite::create();
            mount.plate->addChild(mount.art);
            mount.fire = KingdomArt::place(mount.plate, "flame", 0, 0, 1);
            mount.fire->setVisible(false);
            mount.fire->runAction(RepeatForever::create(Sequence::create(
                ScaleTo::create(.17f, .47f, .54f), ScaleTo::create(.24f, .52f, .46f),
                ScaleTo::create(.16f, .5f, .5f), nullptr)));
            continue;
        }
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
    if (_illustrated)
    {
        const float scale = kingdom_layout::wallScale(_viewport.size);
        const bool tower = kind == Kind::RuneTower || kind == Kind::RuneTowerReinforced;
        const float yScale = tower ? 61.f / wall_facility_art::RUNE_TOWER_CORE_HEIGHT : 1.f;
        return kingdom_layout::facilityAnchor(slot, _viewport, _wallTop) +
               Vec2(designOffset.x, designOffset.y * yScale) * scale;
    }
    const float scale = wall_facility::fitScale(slot, kind, _viewport, _wallTop);
    return wall_facility::anchor(slot, _viewport, _wallTop) + designOffset * scale;
}

void WallFacilityView::refresh(Slot slot)
{
    auto& mount = _mounts[static_cast<size_t>(slot)];
    if (_illustrated)
    {
        if (_laidOut) refreshIllustration(slot, mount);
        return;
    }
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

void WallFacilityView::advanceWind(float delta)
{
    _elapsed += delta;
    _wind.sample(_elapsed);
}

void WallFacilityView::refreshIllustration(Slot slot, Mount& mount)
{
    mount.plate->setPosition(kingdom_layout::facilityAnchor(slot, _viewport, _wallTop));
    mount.plate->setScale(kingdom_layout::wallScale(_viewport.size));
    mount.fire->setVisible(mount.kind == Kind::Brazier);
    if (mount.kind == Kind::Banner && !mount.banner)
    {
        mount.banner = Node::create();
        mount.plate->addChild(mount.banner);
        KingdomArt::place(mount.banner, "flag-pole");
        _wind.flag(mount.banner, -8, 0, .6f, 1);
    }
    if (mount.banner) mount.banner->setVisible(mount.kind == Kind::Banner);
    const char* frame = nullptr;
    switch (mount.kind)
    {
    case Kind::Banner:
    case Kind::None: mount.art->setVisible(false); return;
    case Kind::RuneTower: frame = "tower"; break;
    case Kind::RuneTowerReinforced: frame = "tower-gold"; break;
    case Kind::Ballista: frame = "ballista"; break;
    case Kind::Cauldron: frame = "cauldron"; break;
    case Kind::Brazier: frame = "brazier"; break;
    }
    KingdomArt::frame(mount.art, frame);
}

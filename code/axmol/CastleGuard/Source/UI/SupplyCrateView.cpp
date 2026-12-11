#include "UI/SupplyCrateView.h"

#include "UI/IconView.h"

using namespace ax;

SupplyCrateView* SupplyCrateView::create(wall_supply_art::Kind kind)
{
    auto* view = new SupplyCrateView();
    if (view->init(kind))
    {
        view->autorelease();
        return view;
    }
    delete view;
    return nullptr;
}

bool SupplyCrateView::init(wall_supply_art::Kind kind)
{
    if (!Node::init())
        return false;
    _icon = IconView::create();
    _icon->show(wall_supply_art::frameFor(kind));
    addChild(_icon);
    return true;
}

void SupplyCrateView::layout(const Rect& bounds)
{
    if (bounds.equals(_bounds))
        return;
    _bounds = bounds;
    // 烘焙时箱子以原点为中心；拉伸比例就是实际矩形与设计矩形之比，宽高可以不等比。
    setPosition(Vec2(bounds.getMidX(), bounds.getMidY()));
    setScale(bounds.size.width / wall_supply_art::DESIGN_WIDTH, bounds.size.height / wall_supply_art::DESIGN_HEIGHT);
}

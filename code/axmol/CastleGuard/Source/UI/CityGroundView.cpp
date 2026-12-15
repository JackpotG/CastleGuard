#include "UI/CityGroundView.h"

#include "Scene/CityGroundArt.h"
#include "Scene/GroundArt.h"
#include "Scene/CityLayout.h"
#include "UI/IconView.h"
#include "UI/PanelArt.h"

using namespace ax;

CityGroundView* CityGroundView::create()
{
    auto* view = new CityGroundView();
    if (view->init())
    {
        view->autorelease();
        return view;
    }
    delete view;
    return nullptr;
}

bool CityGroundView::init()
{
    if (!Node::init()) return false;
    _flat = IconView::create();
    addChild(_flat, 0);
    _plot = PanelArt::create();
    addChild(_plot, 1);
    _discs = Node::create();
    addChild(_discs, 2);
    return true;
}

void CityGroundView::layout(const Rect& viewport)
{
    _flat->show(city_ground_art::FRAME_FLAT);
    _flat->setPosition(viewport.origin);
    _flat->setScale(viewport.size.width / ground_art::WIDTH, viewport.size.height / ground_art::CITY_HEIGHT);

    const Vec2 plot = city_layout::futurePlotCenter(viewport);
    const Size half = city_layout::futurePlotHalfSize(viewport.size);
    _plot->clear();
    _plot->border(plot - half, plot + half, Color4F(0.30f, 0.41f, 0.33f, 0.86f), 2.0f);

    // 圆盘：广场、喷泉、树冠、预留位圆点。
    _discs->removeAllChildren();
    for (const auto& disc : city_ground_art::discs(viewport))
    {
        auto* sprite = IconView::create();
        sprite->show(city_ground_art::FRAME_DISC, disc.radius, disc.color);
        sprite->setPosition(disc.center);
        _discs->addChild(sprite);
    }
}

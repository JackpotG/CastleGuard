#include "UI/CityGroundView.h"

#include "Scene/CityGroundArt.h"
#include "Scene/CityLayout.h"
#include "Scene/CastleWorldLayout.h"
#include "UI/IconView.h"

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
    _flat = DrawNode::create();
    addChild(_flat, 0);
    _discs = Node::create();
    addChild(_discs, 1);
    return true;
}

void CityGroundView::layout(const Rect& viewport)
{
    const float left = viewport.getMinX();
    const float bottom = viewport.getMinY();
    const float w = viewport.size.width;
    const float h = viewport.size.height;
    const float right = viewport.getMaxX();
    const float cityTop = viewport.getMaxY();
    const float centerX = left + w * 0.5f;
    const float wallBase = bottom + castle_world_layout::cityWallBase(viewport.size);

    // 平涂的部分：草地底色、两侧与门前的石带、南北向的主路、东西向的横路。
    _flat->clear();
    _flat->drawSolidRect(Vec2(left, bottom), Vec2(right, cityTop), Color4F(0.40f, 0.51f, 0.38f, 1.0f));
    const float roadHalfW = w * 0.065f;
    const float sideWallW = w * 0.025f;
    const Color4F stone(0.43f, 0.46f, 0.46f, 1.0f);
    const Color4F road(0.60f, 0.59f, 0.49f, 1.0f);
    _flat->drawSolidRect(Vec2(left, bottom), Vec2(left + sideWallW, wallBase), stone);
    _flat->drawSolidRect(Vec2(right - sideWallW, bottom), Vec2(right, wallBase), stone);
    _flat->drawSolidRect(Vec2(left, bottom), Vec2(centerX - roadHalfW, bottom + h * 0.018f), stone);
    _flat->drawSolidRect(Vec2(centerX + roadHalfW, bottom), Vec2(right, bottom + h * 0.018f), stone);
    _flat->drawSolidRect(Vec2(centerX - roadHalfW, bottom), Vec2(centerX + roadHalfW, wallBase), road);
    _flat->drawSolidRect(Vec2(left + w * 0.08f, bottom + h * 0.45f), Vec2(right - w * 0.08f, bottom + h * 0.51f), road);
    // 预留的建筑位：浅色边框
    const Vec2 plot = city_layout::futurePlotCenter(viewport);
    const Size half = city_layout::futurePlotHalfSize(viewport.size);
    _flat->drawRect(plot - Vec2(half.width, half.height), plot + Vec2(half.width, half.height),
                    Color4F(0.30f, 0.41f, 0.33f, 0.86f), 2.0f);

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

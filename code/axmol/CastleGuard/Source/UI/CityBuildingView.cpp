#include "UI/CityBuildingView.h"

#include "UI/IconView.h"

#include <algorithm>

using namespace ax;

CityBuildingView* CityBuildingView::create(Kind kind)
{
    auto* view = new CityBuildingView();
    if (view->initWithKind(kind))
    {
        view->autorelease();
        return view;
    }
    AX_SAFE_DELETE(view);
    return nullptr;
}

bool CityBuildingView::initWithKind(Kind kind)
{
    if (!Node::init()) return false;
    _kind = kind;
    if (city_building_art::frameOf(kind))
    {
        _sprite = IconView::create();
        addChild(_sprite);
        // 盾旗独立成层：矢量版里 DrawNode 会把细线排在填色后绘制，盾旗要遮住屋顶细线必须另起一层，
        // 烘焙后保持同样的分层。
        if (city_building_art::signFrameOf(kind))
        {
            _signSprite = IconView::create();
            addChild(_signSprite, 1);
        }
    }
    const char* name = "";
    const char* detail = "";
    switch (kind)
    {
    case Kind::Armory: name = "军械所"; detail = "弓箭强化"; break;
    case Kind::Academy: name = "研究院"; detail = "技能科技"; break;
    case Kind::Wallworks: name = "城防营"; detail = "城墙加固"; break;
    case Kind::Workshop: name = "城堡工坊"; detail = "属性 · 法术 · 城防"; break;
    case Kind::Cottage:
    case Kind::TownShop: break;
    }
    _title = ui::Text::create(name, "Arial", 26);
    _title->setTextColor(Color4B(20, 44, 43, 255));
    _detail = ui::Text::create(detail, "Arial", 18);
    _detail->setTextColor(Color4B(43, 69, 62, 255));
    addChild(_title, 1);
    addChild(_detail, 1);
    return true;
}

void CityBuildingView::layout(const Rect& bounds)
{
    setPosition(bounds.origin);
    setContentSize(bounds.size);
    if (_sprite)
        layoutSprites(bounds.size);
    else
        layoutVector(Rect(Vec2::ZERO, bounds.size));
    _title->setFontSize(std::min(26.0f, bounds.size.width / 4.4f));
    _detail->setFontSize(std::min(18.0f, bounds.size.width / 4.5f));
    _title->setPosition(Vec2(bounds.size.width * .5f, -20));
    _detail->setPosition(Vec2(bounds.size.width * .5f, -43));
}

// 图集帧是按设计分辨率下的占地尺寸烘焙的，节点原点就是占地左下角，所以按占地比例横纵缩放即可。
void CityBuildingView::layoutSprites(const Size& size)
{
    const Size reference = city_building_art::referenceSize(_kind);
    const float scaleX = size.width / reference.width;
    const float scaleY = size.height / reference.height;
    _sprite->show(city_building_art::frameOf(_kind));
    _sprite->setScale(scaleX, scaleY);
    if (_signSprite)
    {
        _signSprite->show(city_building_art::signFrameOf(_kind));
        _signSprite->setScale(scaleX, scaleY);
    }
}

// 没有登记图集帧的建筑：保留原来的矢量绘制，第一次需要时才创建绘制节点。
void CityBuildingView::layoutVector(const Rect& local)
{
    if (!_art)
    {
        _art = DrawNode::create();
        addChild(_art);
    }
    _art->clear();
    city_building_art::draw(_art, _kind, local);
}

bool CityBuildingView::containsWorldPoint(const Vec2& point) const
{
    if (!isVisible()) return false;
    const auto size = getContentSize();
    return Rect(-12, -54, size.width + 24, size.height * 1.20f + 68).containsPoint(convertToNodeSpace(point));
}

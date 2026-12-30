#include "UI/CityBuildingView.h"

#include "UI/IconView.h"
#include "UI/KingdomArt.h"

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

CityBuildingView* CityBuildingView::createIllustrated(Kind kind, Illustration style, Node* streetSigns)
{
    if (kind != Kind::OathTower && kind != Kind::Workshop && kind != Kind::Academy) return create(kind);
    auto* view = new CityBuildingView();
    if (!view->init())
    {
        delete view;
        return nullptr;
    }
    view->autorelease();
    view->_kind = kind;
    const bool tower = kind == Kind::OathTower;
    const bool archive = kind == Kind::Academy;
    auto* art = view->_illustration = Node::create();
    view->addChild(art);
    std::string frame = tower ? "clocktower" : archive ? "archive" : "workshop";
    if (style == Illustration::Courtyard) frame += "-court";
    KingdomArt::place(art, frame);
    if (tower && style == Illustration::Courtyard)
        view->_wind.flag(art, -7 * .65f, 246 * .65f, .42f * .65f, 1);
    if (tower) view->_bell = KingdomArt::place(art, "bell", 0, 157 * .65f, 1);
    auto* nameplate = art;
    if (streetSigns)
    {
        nameplate = view->_streetSign = Node::create();
        streetSigns->addChild(nameplate);
    }
    auto* sign = KingdomArt::place(nameplate, "sign", 0, -35, 1);
    sign->setScale(.405f, .455f);
    KingdomArt::label(nameplate, tower ? "守誓钟楼" : archive ? "守城书阁" : "城堡工坊", 0, -35, archive ? 25 : 23);
    return view;
}

void CityBuildingView::swingBell(float rotation)
{
    if (_bell) _bell->setRotation(rotation);
}

bool CityBuildingView::initWithKind(Kind kind)
{
    if (!Node::init()) return false;
    _kind = kind;
    _sprite = IconView::create();
    addChild(_sprite);
    // 工坊盾旗在屋顶细线之上，独立成层。
    if (city_building_art::signFrameOf(kind))
    {
        _signSprite = IconView::create();
        addChild(_signSprite, 1);
    }
    const char* name = "";
    const char* detail = "";
    switch (kind)
    {
    case Kind::Armory: name = "军械所"; detail = "弓箭强化"; break;
    case Kind::Academy: name = "研究院"; detail = "技能科技"; break;
    case Kind::Wallworks: name = "城防营"; detail = "城墙加固"; break;
    case Kind::OathTower: name = "守誓钟楼"; detail = "守城 · 机件 · 神迹"; break;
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
    if (_illustration)
    {
        _illustration->setPositionX(bounds.size.width * .5f);
        _illustration->setScale(bounds.size.width / 176, bounds.size.height / 200);
        if (_streetSign)
        {
            _streetSign->setPosition(bounds.getMidX(), bounds.getMinY());
            _streetSign->setScale(_illustration->getScaleX(), _illustration->getScaleY());
        }
        return;
    }
    layoutSprites(bounds.size);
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

bool CityBuildingView::containsWorldPoint(const Vec2& point) const
{
    if (!isVisible()) return false;
    const auto size = getContentSize();
    if (_illustration)
        return Rect(-5, -60, size.width + 10, size.height + 68).containsPoint(convertToNodeSpace(point));
    return Rect(-12, -54, size.width + 24, size.height * 1.20f + 68).containsPoint(convertToNodeSpace(point));
}

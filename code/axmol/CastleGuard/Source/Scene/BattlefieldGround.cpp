#include "Scene/BattlefieldGround.h"

#include "Scene/GroundArt.h"
#include "Scene/MoatArt.h"
#include "Scene/MoatBankArt.h"
#include "UI/IconView.h"
#include "UI/KingdomArt.h"

#include <string>

using namespace ax;

BattlefieldGround* BattlefieldGround::create(bool illustrated)
{
    auto* ground = new BattlefieldGround();
    if (ground->init())
    {
        if (illustrated) ground->initForest();
        ground->autorelease();
        return ground;
    }
    delete ground;
    return nullptr;
}

bool BattlefieldGround::init()
{
    if (!Node::init()) return false;
    _terrain = IconView::create();
    addChild(_terrain, 0);
    _bank = Sprite::create();
    addChild(_bank, 1);
    _haze = IconView::create();
    addChild(_haze, 2);
    _props = BattlefieldProps::create();
    addChild(_props, 3);
    return true;
}

void BattlefieldGround::initForest()
{
    _forest = KingdomArt::place(this, "field");
    auto* edge = Node::create();
    _forest->addChild(edge);
    edge->setPositionY(_forest->getContentSize().height);
    // 旷野底图保留给菜单。实战将原画的树梢单独放回林下背景，锚点记录了裁剪前的位置。
    KingdomArt::place(edge, "forest-floor-0");
    KingdomArt::place(edge, "forest-floor-600");
    for (int i = 0; i < 10; ++i)
    {
        auto* crown = KingdomArt::place(edge, "forest-spray-" + std::to_string(i));
        const auto size = crown->getContentSize();
        const auto topLeft = Vec2(0, size.height) - crown->getAnchorPointInPoints();
        crown->setAnchorPoint({0,1});
        crown->setPosition(topLeft);
        _wind.tree(crown);
        if (size.width > 50)
            _wind.leaf(edge, topLeft.x + size.width * .36f, topLeft.y - size.height * .5f, .82f);
    }
    for (int x : {144,576,96,624})
    {
        const float y = x == 144 || x == 576 ? -265.f : -751.f;
        KingdomArt::place(edge, "field-pole-" + std::to_string(x), x, y);
        _wind.flag(edge, x, y, .75f, x < 360 ? 1 : -1, 0, y > -300 ? 166 : 218);
    }
    _wind.sample(0);
}

void BattlefieldGround::advance(float delta)
{
    if (!_forest) return;
    _elapsed += delta;
    _wind.sample(_elapsed);
}

void BattlefieldGround::layout(const Vec2& origin, const Size& visibleSize, float wallTop, const Rect& moat)
{
    _origin = origin;
    _visibleSize = visibleSize;
    _wallTop = wallTop;
    _moat = moat;
    _laidOut = true;
    const Vec2 low(origin.x, wallTop);
    const float depth = origin.y + visibleSize.height - wallTop;
    const float scaleY = depth / ground_art::fieldHeight();
    if (_forest)
    {
        _forest->setPosition(origin.x, origin.y + visibleSize.height);
        _forest->setScale(visibleSize.width / 720.f, depth / 1050.f);
        layoutMoat();
        return;
    }
    _terrain->show(ground_art::FIELD);
    _terrain->setPosition(low);
    _terrain->setScale(visibleSize.width / ground_art::WIDTH, scaleY);
    _haze->show(ground_art::HAZE);
    _haze->setPosition(low);
    _haze->setScale(visibleSize.width / ground_art::HAZE_WIDTH, scaleY);
    layoutMoat();
}

void BattlefieldGround::setMoat(const Rect& moat)
{
    if (!_laidOut || moat.equals(_moat)) return;
    _moat = moat;
    layoutMoat();
}

void BattlefieldGround::layoutMoat()
{
    moat_art::place(_bank, moat_art::Layer::Bank, _moat);
    if (!_forest) _props->layout(_origin, _visibleSize, _wallTop, moat_bank::Channel{_moat});
}

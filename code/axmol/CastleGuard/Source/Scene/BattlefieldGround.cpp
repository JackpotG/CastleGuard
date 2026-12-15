#include "Scene/BattlefieldGround.h"

#include "Scene/GroundArt.h"
#include "Scene/MoatArt.h"
#include "Scene/MoatBankArt.h"
#include "UI/IconView.h"

using namespace ax;

BattlefieldGround* BattlefieldGround::create()
{
    auto* ground = new BattlefieldGround();
    if (ground->init())
    {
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
    _props->layout(_origin, _visibleSize, _wallTop, moat_bank::Channel{_moat});
}

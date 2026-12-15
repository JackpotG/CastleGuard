#include "Scene/BattlefieldGround.h"

#include "Scene/BattlefieldArt.h"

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
    _art = DrawNode::create();
    addChild(_art, 0);
    _props = BattlefieldProps::create();
    addChild(_props, 1);
    return true;
}

void BattlefieldGround::layout(const Vec2& origin, const Size& visibleSize, float wallTop, const Rect& moat)
{
    _origin = origin;
    _visibleSize = visibleSize;
    _wallTop = wallTop;
    _moat = moat;
    _laidOut = true;
    rebuild();
}

void BattlefieldGround::setMoat(const Rect& moat)
{
    if (!_laidOut || moat.equals(_moat)) return;
    _moat = moat;
    rebuild();
}

void BattlefieldGround::rebuild()
{
    moat_bank::Channel channel;
    channel.band = _moat;
    _art->clear();
    // 两个背景二选一：没有熔岩用基础版，有熔岩用熔岩河衔接版（河岸是背景的一部分，已经画在里面）。
    battlefield_art::drawGroundWithMoat(_art, _origin, _visibleSize, _wallTop, channel);
    // 远端的雾画在地面之后：河岸离远端的雾很远（雾从战场 35% 处起），两者不会重叠。
    battlefield_art::drawHaze(_art, _origin, _visibleSize, _wallTop);
    _props->layout(_origin, _visibleSize, _wallTop, channel);
}

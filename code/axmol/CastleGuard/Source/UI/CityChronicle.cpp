#include "UI/CityChronicle.h"

#include "Scene/KingdomLayout.h"
#include "UI/CityBuildingView.h"
#include "UI/KingdomDistrict.h"
#include "UI/CityBowOrder.h"
#include "UI/KingdomArt.h"
#include "Audio/SoundCue.h"

#include <algorithm>
#include <cmath>

using namespace ax;
namespace
{
constexpr float DURATION = 5.85f;
constexpr float PI = 3.14159265f;
const Vec2 BOW(360, -74), BELL(528, -390), SPRING(360, -662);

float step(float low, float high, float x)
{
    const float t = std::clamp((x - low) / (high - low), 0.f, 1.f);
    return t * t * (3 - 2 * t);
}

void flight(Sprite* point, Vec2 start, Vec2 via, Vec2 end, float u)
{
    point->setVisible(u > 0 && u < 1);
    if (!point->isVisible()) return;
    const float v = 1 - u;
    point->setPosition(start * (v * v) + via * (2 * u * v) + end * (u * u));
    point->setOpacity(static_cast<uint8_t>(255 * std::min(1.f, 3 * std::sin(PI * u))));
}

void ripple(Sprite* sprite, Vec2 center, float time, float size, float aspect)
{
    sprite->setVisible(time > 0 && time < 1);
    if (!sprite->isVisible()) return;
    const float scale = size * (.18f + .82f * time);
    sprite->setPosition(center);
    sprite->setScale(scale, scale * aspect);
    sprite->setOpacity(static_cast<uint8_t>(230 * (1 - time)));
}
}

void CityChronicle::init(Node* city, KingdomDistrict* district, Vec2 wallet)
{
    _wallet = wallet;
    _district = district;
    _root = Node::create();
    city->addChild(_root, 5);
    _caption = Node::create();
    _caption->setCascadeOpacityEnabled(true);
    _root->addChild(_caption, 5);
    KingdomArt::place(_caption, "home-inscription");
    _heading = KingdomArt::label(_caption, "", 0, 20, 18, Color4B(255,212,125,255));
    _heading->setAdditionalKerning(3);
    _line = KingdomArt::label(_caption, "", 0, -10, 24, Color4B(255,248,218,255));
    _line->setAdditionalKerning(1);
    _line->enableShadow(Color4B(9,11,22,200),Size(0,-2),0);
    // 闸门和车队从关卡匾下方经过。传令光球、飞入钱包的金币仍在前景。
    _gate = KingdomArt::place(city, "gate-0", 360, -kingdom_layout::depth, 3);
    _cart = KingdomArt::place(city, "cart", 360, -213, 3);
    _orb = KingdomArt::place(_root, "sun-orb", 0, 0, 4);
    _wave = KingdomArt::place(_root, "ripple", 0, 0, 2);
    for (auto& light : _lights) light = KingdomArt::place(_root, "lights", 0, 0, 2);
    for (auto& coin : _coins) coin = KingdomArt::place(_root, "coin", 0, 0, 3);
    reset();
}

void CityChronicle::reset()
{
    _gate->setVisible(false);
    _cart->setVisible(false);
    _welcome.clear();
    _root->setVisible(false);
    for (auto* child : _root->getChildren()) child->setVisible(false);
    _story = CityStory::None;
    _district->tower()->swingBell(0);
    _gateFrame = -1;
    _elapsed = 0;
}

void CityChronicle::begin(CityStory story, bool replay, const CityBowOrder& order)
{
    reset();
    _story = story;
    if (welcoming()) _welcome.begin(_root, *_district, story);
    _replay = replay;
    const auto cue = cityCue(story, replay, order);
    _cueTime = cue.start;
    KingdomArt::fit(_heading, cue.heading, 112);
    KingdomArt::fit(_line, cue.text, 496);
    _root->setVisible(active());
    if (_story == CityStory::Bell) sound::interfaceCue(sound::bell);
    else if (_story == CityStory::Prayer) sound::interfaceCue(sound::prayer);
    else if (_story == CityStory::Convoy) sound::interfaceCue(sound::reward);
    else if (welcoming()) sound::interfaceCue(sound::welcome);
    AXLOGI("[OathTower][City] story={} replay={}", int(story), replay);
}

void CityChronicle::advance(float dt)
{
    if (!active()) return;
    _elapsed += dt;
    if (_elapsed > (welcoming() ? CityWelcome::duration : DURATION)) { reset(); return; }
    showCaption();
    switch (_story)
    {
    case CityStory::Bell: signal(); break;
    case CityStory::Prayer: pray(); break;
    case CityStory::Convoy: convoy(); break;
    case CityStory::Day:
    case CityStory::Twilight:
    case CityStory::Night:
        openGate(step(0, .42f, _elapsed) - step(5.24f, CityWelcome::duration, _elapsed));
        _district->tower()->swingBell(std::sin(_elapsed * 8) * std::exp(-_elapsed * 1.38f) * 24);
        _welcome.sample(_elapsed);
        break;
    case CityStory::None: break;
    }
}

bool CityChronicle::previewMachine() const
{
    return _replay && _story == CityStory::Bell && _elapsed >= CityBowOrder::arrival;
}

void CityChronicle::showCaption()
{
    const float age = _elapsed - _cueTime;
    const float until = welcoming() ? 3.23f - age : std::min(2.65f - age, DURATION - _elapsed);
    _caption->setVisible(age > 0 && until > 0);
    if (!_caption->isVisible()) return;
    const float rise = step(0, .34f, age);
    _caption->setPosition(360, -1148 + 8 * rise);
    _caption->setOpacity(static_cast<uint8_t>(255 * rise * step(0, .45f, until)));
}

void CityChronicle::signal()
{
    _district->tower()->swingBell(std::sin(_elapsed * 10) * std::exp(-_elapsed * .94f) * 24.f);
    const float time = _elapsed - CityBowOrder::launch;
    const Vec2 via(590, -123);
    // 光球抵达弓座的同一帧交接，尾迹继续汇入弓座。前段在钟口蓄光，末段化为光环。
    const float t = std::clamp(time / CityBowOrder::flight, 0.f, 1.f);
    const float after = _elapsed - CityBowOrder::arrival;
    _orb->setPosition(BELL * ((1 - t) * (1 - t)) + via * (2 * t * (1 - t)) + BOW * (t * t));
    _orb->setVisible(after < .33f);
    _orb->setOpacity(static_cast<uint8_t>(255 * step(0, .16f, _elapsed) * (1 - step(0, .33f, after))));
    _orb->setScale(.33f + .20f * step(0, .22f, _elapsed) + .30f * step(0, .3f, after));
    _orb->setRotation(-100 * _elapsed);
    for (size_t i = 0; i < _lights.size(); ++i)
    {
        auto* p = _lights[i];
        const float u = (time - i * .016f) / CityBowOrder::flight;
        p->setScale(.51f - i * .023f);
        flight(p, BELL, via, BOW, u);
    }
    if (after < 0) ripple(_wave, BELL, _elapsed / CityBowOrder::arrival, .94f, 1);
    else ripple(_wave, BOW, after / 1.09f, 1.32f, .56f);
}

void CityChronicle::pray()
{
    for (size_t i = 0; i < _lights.size(); ++i)
    {
        auto* p = _lights[i];
        const auto& windows = _district->windows();
        const auto start = windows[i % windows.size()];
        if (_elapsed < _cueTime)
        {
            const float u = (_elapsed - .34f - (i * 7 % 13) * .036f) / 1.28f;
            p->setScale(.38f);
            flight(p, start, {(start.x + 360) * .5f, start.y + 135}, SPRING, u);
        }
        else
        {
            const float u = (_elapsed - _cueTime - i * .038f) / 1.4f;
            p->setScale(.53f - i * .019f);
            flight(p, SPRING, {360 + std::sin(i * 1.12f) * 70, -327}, BOW, u);
        }
    }
    if (_elapsed < 3.5f) ripple(_wave, {360,-714}, (_elapsed - 1.41f) / 1.8f, 1.33f, .6f);
    else ripple(_wave, BOW, (_elapsed - 3.5f) / 1.25f, 1.4f, .65f);
}

void CityChronicle::openGate(float amount)
{
    const int frame = static_cast<int>(std::round(8 * amount));
    if (_gateFrame != frame)
    {
        _gateFrame = frame;
        KingdomArt::frame(_gate, "gate-" + std::to_string(frame));
        _gate->setVisible(frame > 0);
    }
    _gate->setColor(_district->wallTint());
}

void CityChronicle::convoy()
{
    openGate(step(.05f, .65f, _elapsed) - step(1.45f, 1.98f, _elapsed));
    const float progress = step(.42f, 3.83f, _elapsed);
    const Vec2 cart(360 - 77 * step(.55f, .98f, progress), -212 - 268 * progress + std::sin(81 * progress));
    _cart->setVisible(progress > 0);
    _cart->setScale(.27f + .12f * progress);
    _cart->setPosition(cart);
    _cart->setOpacity(static_cast<uint8_t>(255 * (1 - step(4.82f, 5.4f, _elapsed)) * step(0, .04f, progress)));
    // 只播放运送表现。入账由远征结算或关卡结算完成，重温故事不会改变资源。
    for (size_t i = 0; i < _coins.size(); ++i)
        flight(_coins[i], cart + Vec2(0, 21), {37, -633}, _wallet, (_elapsed - 3.24f - i * .1f) / 1.04f);
    ripple(_wave, _wallet, (_elapsed - 4.27f) / 1.12f, .57f, .79f);
}

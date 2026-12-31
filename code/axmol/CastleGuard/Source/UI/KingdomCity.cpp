#include "Audio/SoundCue.h"
#include "UI/KingdomCity.h"

#include "Scene/KingdomLayout.h"
#include "UI/CityBuildingView.h"
#include "UI/KingdomArt.h"
#include "UI/KingdomDistrict.h"
#include "UI/KingdomWallet.h"
#include "UI/MonsterBook.h"

#include <cmath>

using namespace ax;
namespace
{
const Rect fountain(258,-795,204,171);
}

bool KingdomCity::init()
{
    if (!Node::init()) return false;
    _district = KingdomDistrict::create();
    if (!_district)
    {
        AXLOGE("[OathTower][Art] cannot load kingdom/district.json");
        return false;
    }
    addChild(_district);
    // 门槛跨过两幅底图，位于夜景之上、活动闸门与车队之下。只在城内出现。
    _gateFoot = KingdomArt::place(this, "gate-foot", 0, -kingdom_layout::depth, 2);
    _glow = KingdomArt::place(this, "lights", 167, -450, 3);
    // 城门匾额与弓座共轴。底部只展示资产，运输终点取钱包本身的金币位置。
    const auto plaque = kingdom_layout::stagePlaque;
    KingdomArt::place(this, "gate-stage", plaque.x, plaque.y, 4);
    _stage = KingdomArt::label(this, "", plaque.x, plaque.y, 25, Color4B(255,244,203,255), 5);
    _wallet = KingdomWallet::create();
    addChild(_wallet, 6);
    const auto counters = kingdom_layout::cityWallets();
    _wallet->layout(counters);
    KingdomArt::place(this, "ledger", kingdom_layout::width * .5f, counters[0].getMidY(), 5);
    _story.init(this, _district, _wallet->goldTarget());
    return true;
}

void KingdomCity::layout(const Rect& viewport)
{
    setPosition(viewport.getMinX(), viewport.getMaxY());
    setScale(viewport.size.width / kingdom_layout::width, viewport.size.height / kingdom_layout::height);
}

void KingdomCity::setAmounts(long long coins, int crystals)
{
    _wallet->setAmounts(coins, crystals);
}

void KingdomCity::open(int stage, int tier, bool autoBow)
{
    _story.reset();
    _clock.follow(std::nullopt);
    syncLight();
    _order.reset(tier, autoBow);
    queue(CityStory::None);
    _elapsed = 0;
    if (_book) _book->setVisible(false);
    setStage(stage);
    advance(0);
}

void KingdomCity::setStage(int stage)
{
    KingdomArt::fit(_stage, "第 " + std::to_string(stage) + " 关", 142);
}

void KingdomCity::requestBow(int tier, bool autoBow)
{
    _order.request(tier, autoBow);
    if (_story.sending()) _story.reset();
}

CityBowOrder::Pose KingdomCity::bowPose() const
{
    auto pose = _order.display();
    if (_story.previewMachine()) pose.mounted = true;
    return pose;
}

void KingdomCity::teachBook(bool lesson)
{
    _teachBook = lesson;
    if (_book) _book->teach(lesson);
}

bool KingdomCity::reading() const { return _book && _book->isVisible(); }

void KingdomCity::play(CityStory story, bool replay)
{
    if (isWelcome(story)) _order.welcome();
    _story.begin(story, replay, _order);
}

KingdomCity::Action KingdomCity::touch(Vec2 point)
{
    const auto p = convertToNodeSpace(point);
    if (reading())
    {
        const auto story = _book->touch(p);
        if (story != CityStory::None) queue(story, true);
    }
    else if (_district->archive()->containsWorldPoint(point))
    {
        if (!_book)
        {
            _book = MonsterBook::create();
            addChild(_book, 20);
            _book->teach(_teachBook);
        }
        sound::interfaceCue(sound::page);
        _book->open(_guardHits, _codex);
    }
    else if (p.y >= -kingdom_layout::depth) return Action::EnterBattle;
    else if (_district->workshop()->containsWorldPoint(point)) return Action::Workshop;
    else if (_district->tower()->containsWorldPoint(point)) return Action::Tower;
    else if (fountain.containsPoint(p)) queue(CityStory::Prayer, true);
    return Action::None;
}

void KingdomCity::syncLight()
{
    if (!_clock.sample(std::time(nullptr))) return;
    _district->setPeriod(_clock.period());
    _gateFoot->setColor(_district->wallTint());
    AXLOGI("[OathTower][City] period={}", int(_clock.period()));
}

#if CG_DEBUG_TOOLS
void KingdomCity::previewGreeting(std::optional<CityTime> period)
{
    interruptWelcome();
    _clock.follow(period);
    syncLight();
    if (period) queue(greetingFor(*period), true);
}
#endif

void KingdomCity::interruptWelcome()
{
    if (isWelcome(_next)) queue(CityStory::None);
    if (_story.welcoming()) _story.reset();
}

void KingdomCity::advance(float dt)
{
    if (reading()) { interruptWelcome(); _book->advance(dt); return; }
    _elapsed += dt;
    // 主场景只在所有面板关闭后推进城内时间。连续拨动只传达最后一条有效指令。
    if (dt > 0 && _order.pending())
    {
        if (!_story.sending()) play(CityStory::Bell, false);
        if (_order.deliver(_story.elapsed() + dt))
            AXLOGI("[KingdomUI] bell arrived tier={} mounted={}", _order.display().tier, _order.display().mounted);
    }
    else if (dt > 0 && _next != CityStory::None && (!_story.sending() || _story.elapsed() >= 2.65f) &&
             !(_story.welcoming() && _next == CityStory::Convoy && !_replayNext))
    {
        play(_next, _replayNext);
        queue(CityStory::None);
    }
    _story.advance(dt);
    const int opacity = _district->night();
    const int speed = dt > 0 ? std::max(1, static_cast<int>(dt * 315)) : 255;
    const int goal = _story.lanterns() ? 255 : 0;
    if (opacity != goal)
    {
        const int shade = opacity + std::clamp(goal - opacity, -speed, speed);
        _district->setNight(static_cast<uint8_t>(shade));
        _gateFoot->setColor(_district->wallTint());
    }
    _district->sampleEnvironment(_elapsed, _clock.period());
    _district->advanceStreet(dt, _clock.period(), welcoming() ? _story.elapsed() : -1.f);
    _glow->setScale(.83f + .09f * std::sin(_elapsed * 4.6f));
    _glow->setOpacity(static_cast<uint8_t>(139 + 38 * std::sin(_elapsed * 7.23f)));
}

GuideSpot KingdomCity::spot(GuideTarget target)
{
    using T = GuideTarget;
    if (reading()) return target == T::Archive ? GuideSpot::done() : _book->spot(target);
    switch (target)
    {
    case T::Gate: return GuideSpot::local(this, {233, -215, 254, 95});
    case T::Workshop: return GuideSpot::control(_district->workshop());
    case T::Tower: return GuideSpot::control(_district->tower());
    case T::Archive: return GuideSpot::control(_district->archive());
    case T::LeaveBook: return GuideSpot::done();
    case T::Fountain:
        return _next == CityStory::Prayer || illuminated() ? GuideSpot::done() : GuideSpot::local(this, fountain);
    default: return {};
    }
}

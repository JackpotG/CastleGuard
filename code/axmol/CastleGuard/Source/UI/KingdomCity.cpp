#include "UI/KingdomCity.h"

#include "Scene/KingdomLayout.h"
#include "UI/CityBuildingView.h"
#include "UI/KingdomArt.h"
#include "UI/KingdomDistrict.h"
#include "UI/KingdomWallet.h"
#include "UI/MonsterBook.h"

#include <cmath>

using namespace ax;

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
    _narration = KingdomArt::place(this, "legend", 360, -1130, 6);
    _caption = KingdomArt::label(this, "", 360, -1130, 23, Color4B(255,237,190,255), 7);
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
    _order.reset(tier, autoBow);
    queue(CityStory::None);
    _elapsed = 0;
    if (_book) _book->setVisible(false);
    KingdomArt::fit(_stage, "第 " + std::to_string(stage) + " 关", 142);
    advance(0);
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

bool KingdomCity::reading() const { return _book && _book->isVisible(); }

void KingdomCity::play(CityStory story, bool replay)
{
    _story.begin(story, replay, story == CityStory::Bell && !replay && _order.recalling());
    _elapsed = 6;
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
        }
        _book->open(_guardHits);
    }
    else if (p.y >= -kingdom_layout::depth) return Action::EnterBattle;
    else if (_district->workshop()->containsWorldPoint(point)) return Action::Workshop;
    else if (_district->tower()->containsWorldPoint(point)) return Action::Tower;
    else if (Rect(258, -795, 204, 171).containsPoint(p)) queue(CityStory::Prayer, true);
    return Action::None;
}

void KingdomCity::advance(float dt)
{
    if (reading()) { _book->advance(dt); return; }
    _elapsed += dt;
    // 主场景只在所有面板关闭后推进城内时间。连续拨动只传达最后一条有效指令。
    if (dt > 0 && _order.pending())
    {
        if (!_story.sending()) play(CityStory::Bell, false);
        if (_order.deliver(_story.elapsed() + dt))
            AXLOGI("[KingdomUI] bell arrived tier={} mounted={}", _order.display().tier, _order.display().mounted);
    }
    else if (dt > 0 && _next != CityStory::None && (!_story.sending() || _story.elapsed() >= 2.65f))
    {
        play(_next, _replayNext);
        queue(CityStory::None);
    }
    _story.advance(dt);
    const int opacity = _district->night();
    const int speed = std::max(1, static_cast<int>(dt * 315));
    const int goal = illuminated() ? 255 : 0;
    if (opacity != goal)
    {
        const int shade = opacity + std::clamp(goal - opacity, -speed, speed);
        _district->setNight(static_cast<uint8_t>(shade));
        _gateFoot->setColor(Color3B(255 - 116 * shade / 255, 255 - 102 * shade / 255, 255 - 64 * shade / 255));
    }
    _glow->setScale(.83f + .09f * std::sin(_elapsed * 4.6f));
    _glow->setOpacity(static_cast<uint8_t>(139 + 38 * std::sin(_elapsed * 7.23f)));
    const bool caption = _story.active() || _elapsed < 5.2f;
    _narration->setVisible(caption);
    _caption->setVisible(caption);
    if (caption)
    {
        const char* line = _story.active() ? _story.text() : "「神明留下了弓，守钟匠为它造了一双手。」";
        if (_caption->getString() != line) KingdomArt::fit(_caption, line, 528);
        const auto alpha = static_cast<uint8_t>(_story.active() ? 255 : 255 * std::clamp((5.2f - _elapsed) * 1.7f, 0.f, 1.f));
        _narration->setOpacity(alpha);
        _caption->setOpacity(alpha);
    }
}

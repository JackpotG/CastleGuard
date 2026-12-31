#pragma once
#include "UI/GuideSpot.h"
#include "Campaign/CollectionModel.h"

#include "UI/CityChronicle.h"
#include "UI/CityBowOrder.h"

class KingdomDistrict;
class KingdomWallet;
class MonsterBook;

class KingdomCity final : public ax::Node
{
public:
    enum class Action { None, EnterBattle, Workshop, Tower };
    CREATE_FUNC(KingdomCity);
    void layout(const ax::Rect& viewport);
    void open(int stage, int tier, bool autoBow);
    void setStage(int stage);
    GuideSpot spot(GuideTarget target);
    void requestBow(int tier, bool autoBow);
    void leaveTower(int tier, bool autoBow) { _order.leaveTower(tier, autoBow); }
    bool depart(int tier, bool autoBow) { return _order.depart(tier, autoBow); }
    bool welcoming() const { return _story.welcoming(); }
    bool awaitingBell() const { return _order.pending(); }
    CityBowOrder::Pose bowPose() const;
    Action touch(ax::Vec2 screenPoint);
    void setAmounts(long long coins, int crystals);
    void setGuardHits(int count) { _guardHits = count; }
    // 手记按这份图鉴进度显示。每次回到王城时由场景交来最新的一份。
    void setCodex(const CodexProgress& progress) { _codex = progress; }
    // 手记教学期间持盾兵按完整记录显示。
    void teachBook(bool lesson);
    void queue(CityStory story, bool replay = false) { _next = story; _replayNext = replay; }
    bool canWelcome() const
    {
        return !reading() && !_order.pending() && !_story.active() &&
               (_next == CityStory::None || (_next == CityStory::Convoy && !_replayNext));
    }
    void syncLight();
    void welcome() { play(greetingFor(_clock.period()), false); }
#if CG_DEBUG_TOOLS
    void previewGreeting(std::optional<CityTime> period);
#endif
    void interruptWelcome();
    void advance(float dt);
    bool blessing() const { return _story.blessing(); }
    bool illuminated() const { return _story.lanterns(); }
    ax::Color3B wallTint() const { return _gateFoot->getColor(); }
    bool reading() const;

private:
    bool init() override;
    void play(CityStory story, bool replay);
    ax::Sprite *_gateFoot = nullptr, *_glow = nullptr;
    ax::Label* _stage = nullptr;
    KingdomDistrict* _district = nullptr;
    KingdomWallet* _wallet = nullptr;
    MonsterBook* _book = nullptr;
    CityClock _clock;
    CityChronicle _story;
    CityStory _next = CityStory::None;
    CityBowOrder _order;
    bool _replayNext = false;
    float _elapsed = 0;
    int _guardHits = 2;
    CodexProgress _codex;
    bool _teachBook = false;
};

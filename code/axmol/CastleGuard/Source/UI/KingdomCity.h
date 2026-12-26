#pragma once
#include "UI/GuideSpot.h"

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
    GuideSpot spot(GuideTarget target);
    void requestBow(int tier, bool autoBow);
    bool awaitingBell() const { return _order.pending(); }
    CityBowOrder::Pose bowPose() const;
    Action touch(ax::Vec2 screenPoint);
    void setAmounts(long long coins, int crystals);
    void setGuardHits(int count) { _guardHits = count; }
    void queue(CityStory story, bool replay = false) { _next = story; _replayNext = replay; }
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
    CityChronicle _story;
    CityStory _next = CityStory::None;
    CityBowOrder _order;
    bool _replayNext = false;
    float _elapsed = 0;
    int _guardHits = 2;
};

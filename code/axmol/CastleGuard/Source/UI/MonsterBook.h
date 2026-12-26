#pragma once
#include "UI/GuideSpot.h"

#include "Battle/MonsterCatalog.h"
#include "Battle/MonsterGuard.h"
#include "UI/CityStories.h"
#include "UI/GuardImpactView.h"
#include "axmol.h"

class MonsterView;

// 内容图层惰性创建。手记里试箭只变更本页样本，绝不调用战场伤害或交易入口。
class MonsterBook final : public ax::Node
{
public:
    CREATE_FUNC(MonsterBook);
    void open(int guardHits);
    GuideSpot spot(GuideTarget target);
    CityStory touch(const ax::Vec2& point);
    void advance(float dt);

private:
    bool init() override;
    void showSection(int section);
    void showEntries();
    void showStories();
    void select(size_t cell);
    void showHero();
    void tryGuard(DamageKind damage);
    const MonsterCatalog::Sighting* entryAt(size_t cell) const;

    std::optional<MonsterCatalog> _catalog;
    ax::Node *_list = nullptr, *_detail = nullptr;
    MonsterView* _hero = nullptr;
    MonsterGuard _guard;
    GuardImpactView _impact;
    int _section = 0;
    int _hits = 2;
    size_t _page = 0, _cell = 0;
    float _time = 0;
    const char* _observation = "";
};

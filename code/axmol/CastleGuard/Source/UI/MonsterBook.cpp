#include "Audio/SoundCue.h"
#include "UI/MonsterBook.h"
#include "UI/Epigraph.h"

#include "Campaign/CampaignCatalog.h"
#include "UI/KingdomArt.h"
#include "UI/MonsterView.h"

#include <cmath>

using namespace ax;
namespace
{
const Color4B INK(65, 36, 33, 255), OCHRE(121, 70, 33, 255), IVORY(255, 241, 196, 255);
constexpr float TAB_Y = -605;
constexpr float PAGE_Y = -1212;
constexpr int STORIES = 2;

Vec2 slotCenter(size_t index)
{
    return {123.f + (index % MonsterCatalog::columns) * 158.f,
            -694.f - (index / MonsterCatalog::columns) * 135.f};
}

bool inside(Vec2 point, Vec2 center, float w, float h)
{
    return Rect(center.x - w * .5f, center.y - h * .5f, w, h).containsPoint(point);
}

void verse(Node* parent, std::string_view line, float x, float y, float w)
{
    auto* note = Epigraph::create();
    parent->addChild(note, 1);
    note->layout(line, w, Epigraph::Surface::Paper);
    note->setPosition(x, y);
}

void button(Node* parent, float x, float y, const char* frame, const std::string& title,
            int font, Color4B color = IVORY)
{
    KingdomArt::place(parent, frame, x, y);
    KingdomArt::label(parent, title, x, y, font, color);
}

struct Portrait
{
    float dx, dy, radius;
};

Portrait sizeFor(MonsterType type)
{
    switch (type)
    {
    case MonsterType::Boss: return {0, 17, 72};
    case MonsterType::Buckler: return {9, 1, 73};
    case MonsterType::Shield: return {0, 1, 71};
    case MonsterType::Aegis: return {0, -9, 70};
    case MonsterType::Ranged: return {-21, 0, 77};
    case MonsterType::Summoner: return {-14, 9, 74};
    case MonsterType::Bomber: return {5, 15, 71};
    case MonsterType::Flyer: return {0, -2, 73};
    case MonsterType::Rager: return {0, 11, 78};
    case MonsterType::Ghost: return {0, -8, 86};
    default: return {0, 0, 81};
    }
}
}

bool MonsterBook::init()
{
    if (!Node::init()) return false;
    _catalog.emplace(CampaignCatalog::shared().campaign().levels());
    KingdomArt::place(this, "paper");
    KingdomArt::label(this, "守 城 手 记", 360, -57, 36);
    KingdomArt::place(this, "close", 634, -66, 4);
    _list = Node::create();
    _detail = Node::create();
    addChild(_list, 1);
    addChild(_detail, 2);
    _impact.init(this, 3);
    return true;
}

void MonsterBook::open(int guardHits, const CodexProgress& progress)
{
    _hits = guardHits;
    _progress = progress;
    setVisible(true);
    showSection(_section);
    AXLOGI("[OathTower][Book] opened ordinary={} bosses={}", _catalog->entries(false).size(), _catalog->entries(true).size());
}

CodexState MonsterBook::shown(MonsterType type) const
{
    return shownState(_progress.stateOf(type), type, _teaching);
}

void MonsterBook::teach(bool lesson)
{
    if (_teaching == lesson) return;
    _teaching = lesson;
    if (_list->getChildrenCount() > 0 && _section != STORIES && entryAt(_cell)) refresh();
}

// 整页重画（先清空再画），保留当前分页和选中的格子；试射样本回到初始状态。
void MonsterBook::refresh()
{
    showSection(_section);
}

const MonsterCatalog::Sighting* MonsterBook::entryAt(size_t cell) const
{
    return _catalog->slot(_section == 1, _page, cell);
}

void MonsterBook::showSection(int section)
{
    _impact.clear();
    _list->removeAllChildren();
    _detail->removeAllChildren();
    _hero = nullptr;
    if (section != _section) _page = _cell = 0;
    _section = section;
    const char* tabs[] = {"普通怪物", "首领", "王城纪事"};
    for (int i = 0; i < 3; ++i)
    {
        const bool active = i == section;
        button(_list, 148 + i * 212, TAB_Y, active ? "tab" : "tab-off", tabs[i], 25, active ? IVORY : OCHRE);
    }
    if (section == STORIES) showStories();
    else select(_cell);
}

void MonsterBook::showEntries()
{
    for (size_t i = 0; i < MonsterCatalog::pageSize; ++i)
    {
        const auto pos = slotCenter(i);
        const auto* sighting = entryAt(i);
        if (!sighting)
        {
            auto* empty = KingdomArt::place(_list, "empty", pos.x, pos.y);
            empty->setScale(.52f);
            empty->setOpacity(85);
            continue;
        }
        const auto type = sighting->type;
        const bool selected = i == _cell;
        const auto state = shown(type);
        if (selected)
        {
            auto* rim = KingdomArt::place(_list, "selected", pos.x, pos.y + 4);
            rim->setScale(.54f);
            if (state != CodexState::Unseen) KingdomArt::place(_list, "tag", pos.x, pos.y - 43);
        }
        if (state == CodexState::Unseen)
        {
            // 没遇见过：只留一个锁定的空格，名字和样子都不露。
            auto* lock = KingdomArt::place(_list, "empty", pos.x, pos.y);
            lock->setScale(.52f);
            lock->setOpacity(selected ? 190 : 140);
            KingdomArt::label(_list, "？", pos.x, pos.y + 2, 46, OCHRE);
            continue;
        }
        const auto art = sizeFor(type);
        auto* view = MonsterView::create();
        _list->addChild(view, 1);
        const float scale = type == MonsterType::Flyer ? .35f : .395f;
        view->setPosition(pos.x + art.dx * scale, pos.y + 5 - (art.radius + art.dy) * scale);
        view->show(type, art.radius * scale, MonsterGuard::kindOf(type) != MonsterGuard::Kind::None);
        KingdomArt::label(_list, MonsterCatalog::lines(state, *sighting).name, pos.x, pos.y - 43, 23,
                          selected ? IVORY : INK);
    }
    const bool bosses = _section == 1;
    const size_t pages = _catalog->pageCount(bosses);
    if (pages > 1)
    {
        if (_page) KingdomArt::place(_list, "prev", 100, PAGE_Y);
        if (_page + 1 < pages) KingdomArt::place(_list, "next", 620, PAGE_Y);
        KingdomArt::label(_list, StringUtils::format("第 %d / %d 页", int(_page + 1), int(pages)), 360, PAGE_Y, 24, OCHRE);
    }
    else
    {
        int collected = 0;
        for (const auto& entry : _catalog->entries(bosses))
            collected += _progress.stateOf(entry.type) == CodexState::Collected;
        const auto title = StringUtils::format("已收录 %d / %d 种", collected, int(_catalog->entries(bosses).size()));
        KingdomArt::label(_list, title, 585, PAGE_Y, 21, OCHRE);
    }
}

void MonsterBook::select(size_t cell)
{
    const auto* item = entryAt(cell);
    if (!item) return;
    _cell = cell;
    _observation = "";
    _guard.reset(item->type, _hits);
    showEntries();
    showHero();
    AXLOGI("[OathTower][Book] selected {} first={}", monsterTypeId(item->type), item->stage);
}

void MonsterBook::showHero()
{
    _detail->removeAllChildren();
    const auto& item = *entryAt(_cell);
    const auto lines = MonsterCatalog::lines(shown(item.type), item);
    _time = 0;
    if (lines.portrait)
    {
        const auto art = sizeFor(item.type);
        _hero = MonsterView::create();
        _detail->addChild(_hero);
        // 让抡拳、伸手和着地点火花留在手记插画之内，缩略图和战斗体型不受影响。
        const bool reachesDown = item.type == MonsterType::Rager || item.type == MonsterType::Ghost;
        const float radius = reachesDown ? 59.f : item.type == MonsterType::Healer ? 64.f : art.radius * .87f;
        _hero->setPosition(360 + art.dx, -(reachesDown ? 234 : 248 + art.dy) - radius);
        _hero->show(item.type, radius, _guard.active(), _guard.cracked());
    }
    else
    {
        // 没遇见过：插画位置放一个锁定的空格。
        _hero = nullptr;
        auto* lock = KingdomArt::place(_detail, "empty", 360, -285);
        lock->setScale(1.f);
        lock->setOpacity(150);
        KingdomArt::label(_detail, "？", 360, -283, 96, OCHRE);
    }
    button(_detail, 360, -399, "hero-name", lines.portrait ? lines.name : "？？？", 37);
    const std::string first = lines.portrait ? lines.first : "尚未遇见";
    KingdomArt::fit(KingdomArt::label(_detail, "", 360, -464, 23, OCHRE), first, 606);
    const std::string tactic = !lines.portrait ? "？" : *_observation ? _observation : lines.tactic;
    KingdomArt::fit(KingdomArt::label(_detail, "", 360, -511, 25, INK), tactic, 630);
    // 单页图鉴的页脚留给见闻。翻页按钮出现时，避开两侧热区。
    const std::string note = lines.portrait ? lines.note : "？";
    if (_catalog->pageCount(_section == 1) > 1)
        verse(_detail, note, 360, -539, 614);
    else
        verse(_detail, note, 276, PAGE_Y, 446);
    if (!lines.collected || MonsterGuard::kindOf(item.type) == MonsterGuard::Kind::None) return;
    button(_detail, 571, -245, "tag", _guard.active() ? "试射" : "复原", 23);
    if (_guard.needsMagic()) button(_detail, 571, -307, "tag", "施法破封", 22);
    if (_guard.active() && item.type == MonsterType::Buckler)
        button(_detail, 571, -307, "tag", "余 " + std::to_string(_guard.remaining()) + " 次", 22);
}

void MonsterBook::tryGuard(DamageKind damage)
{
    _impact.clear();
    if (!_guard.active())
    {
        _guard.reset(entryAt(_cell)->type, _hits);
        _observation = "";
    }
    else
    {
        const auto hit = _guard.intercept(damage, false);
        sound::interfaceCue(sound::guard(hit.broken, hit.kind == MonsterGuard::Kind::Wood));
        _impact.play(hit, hit.kind == MonsterGuard::Kind::Wood ? Vec2(401, -286) : Vec2(360, -285), 2.1f);
        if (hit.kind == MonsterGuard::Kind::Wood)
            _observation = hit.broken ? "木盾碎裂。下一箭就能伤到本体。" : "木盾裂开了。继续射击！";
        else if (hit.kind == MonsterGuard::Kind::Seal)
            _observation = hit.broken ? "青光散尽，法术也伤到了本体。现在可以放箭。" : "箭折在青光里。物理攻击无法破封。";
        else _observation = "金环已碎，下一击就能伤到本体。";
        AXLOGI("[OathTower][Book] impact blocked={} broken={}", hit.blocked, hit.broken);
    }
    showHero();
    _hero->runAction(Sequence::create(ScaleTo::create(.06f, 1.035f, .95f), ScaleTo::create(.14f, 1.f), nullptr));
}

void MonsterBook::showStories()
{
    const auto tower = KingdomArt::place(_detail, "clocktower", 360, -326);
    tower->setScale(.535f);
    auto* bell = KingdomArt::place(_detail, "bell", 360, -217, 1);
    bell->setScale(.356f);
    button(_detail, 360, -399, "hero-name", "守誓钟楼", 37);
    KingdomArt::label(_detail, "轻触下方篇章，在王城重温往事", 360, -491, 23, OCHRE);
    auto* leaf = KingdomArt::place(_list, "story-leaf", 360, -907);
    leaf->setLocalZOrder(-1);
    for (size_t i = 0; i < CITY_STORIES.size(); ++i)
    {
        const auto& story = CITY_STORIES[i];
        const float y = -686.f - 176 * i;
        KingdomArt::place(_list, story.icon, 101, y - 34);
        KingdomArt::label(_list, story.title, 227, y, 29, INK);
        auto* detail = KingdomArt::label(_list, "", 151, y - 44, 22, OCHRE);
        detail->setAnchorPoint({0, .5f});
        KingdomArt::fit(detail, story.detail, 502);
        verse(_list, story.note, 402, y - 89, 502);
    }
    KingdomArt::label(_detail, "重温故事不消耗资源，也不改变守城指令", 360, PAGE_Y, 21, OCHRE);
}

GuideSpot MonsterBook::spot(GuideTarget target)
{
    using T = GuideTarget;
    if (target == T::Enemy)
    {
        if (_section || _page)
        {
            _page = _cell = 0;
            showSection(0);
        }
        for (size_t i = 0; i < MonsterCatalog::pageSize; ++i)
            if (auto* entry = entryAt(i); entry && entry->type == MonsterType::Buckler)
                return _cell == i ? GuideSpot::done() :
                    GuideSpot::local(this, {slotCenter(i) - Vec2(70,65), {140,116}});
        return {};
    }
    if (target == T::Strike)
        return *_observation ? GuideSpot::done() : GuideSpot::local(this, {503,-273,136,56});
    if (target == T::Boss || target == T::Stories)
    {
        const int section = target == T::Boss ? 1 : STORIES;
        return _section == section ? GuideSpot::done() :
            GuideSpot::local(this, {51.f + section * 212, TAB_Y - 29, 194, 58});
    }
    if (target == T::LeaveBook) return GuideSpot::local(this, {594,-106,80,80});
    return {};
}

CityStory MonsterBook::touch(const Vec2& p)
{
    if (inside(p, {634,-66}, 90, 96))
    {
        sound::interfaceCue(sound::close);
        setVisible(false);
    }
    else if (inside(p, {360,TAB_Y}, 640, 73))
    {
        sound::interfaceCue(sound::page);
        showSection(std::clamp(static_cast<int>((p.x - 42.f) / 212), 0, 2));
    }
    else if (_section == STORIES)
    {
        for (size_t i = 0; i < CITY_STORIES.size(); ++i)
            if (inside(p, {360, -725.f - 176 * i}, 630, 166))
            {
                setVisible(false);
                return CITY_STORIES[i].kind;
            }
    }
    else if (p.y < -1166 && _catalog->pageCount(_section == 1) > 1)
    {
        if (p.x < 175 && _page) --_page;
        else if (p.x > 545 && _page + 1 < _catalog->pageCount(_section == 1)) ++_page;
        else return CityStory::None;
        sound::interfaceCue(sound::page);
        _cell = 0;
        showSection(_section);
    }
    else if (p.y < -640)
    {
        for (size_t i = 0; i < MonsterCatalog::pageSize; ++i)
            if (inside(p, slotCenter(i) - Vec2(0, 7), 152, 134) && entryAt(i))
            {
                sound::interfaceCue(sound::touch);
                _cell = i;
                showSection(_section);
                break;
            }
    }
    else if (const auto* selected = entryAt(_cell);
             selected && shown(selected->type) == CodexState::Collected &&
             MonsterGuard::kindOf(selected->type) != MonsterGuard::Kind::None)
    {
        if (_guard.needsMagic() && inside(p, {571,-307}, 154, 60)) tryGuard(DamageKind::Magic);
        else if (inside(p, {571,-245}, 154, 60) || inside(p, {360,-235}, 260, 240))
            tryGuard(DamageKind::Attack);
    }
    return CityStory::None;
}

void MonsterBook::advance(float dt)
{
    _impact.advance(dt);
    if (!_hero) return;
    // 手记只采样表现，不生成伤害、弹丸或召唤物。每次翻看都从完整起手前开始。
    constexpr float period = 2.5f, release = 1.43f;
    _time = std::fmod(_time + dt, 2 * period);
    const float t = std::fmod(_time, period);
    const auto action = MonsterAttack::actionFor(entryAt(_cell)->type);
    const float until = t < release ? release - t : -1.f;
    const float since = t < release ? -1.f : t - release;
    const unsigned strikes = (_time >= period ? 1u : 0u) + (since >= 0 ? 1u : 0u);
    _hero->pose({action, until, since, period, strikes}, Vec2(0, -370), _time * 2.2f);
    if (_guard.needsMagic()) _hero->animateVeil(_time * 2.2f);
}

#include "Battle/BattleTutorial.h"

#include "Battle/MonsterCatalog.h"

void BattleTutorial::begin(const std::vector<LevelConfig>& levels, size_t index)
{
    *this = {};
    if (index >= levels.size()) return;
    _enabled = true;
    const auto& id = levels[index].id;
    if (id == "c1-01") _lesson = 1;
    if (id == "c1-02") _lesson = 2;
    if (id == "c1-03") _lesson = 3;
    if (id == "c1-04") _lesson = 4;
    if (id == "c1-05") _lesson = 5;
    // 手记、开战前的见闻和见敌后的战法共用首次出现的关卡。多种同关初遇时只读一条，首领优先。
    const MonsterCatalog journal(levels);
    _flanksSeen = journal.firstFlankStage() && journal.firstFlankStage() <= index;
    for (bool bosses : {true, false})
        for (const auto& entry : journal.entries(bosses))
        {
            if (entry.stage <= 0) continue;
            if (size_t(entry.stage) <= index) _introduced.set(static_cast<size_t>(entry.type));
            else if (size_t(entry.stage) == index + 1 && !*_note) _note = monsterEntry(entry.type).note;
        }
}

void BattleTutorial::spawned(MonsterType type, bool flank)
{
    if (!_enabled) return;
    if (_lesson)
    {
        switch (_lesson)
        {
        case 1: show("按住屏幕连续射击，拖动手指瞄准", Goal::Hold); break;
        case 2: show("按住左右拖动，瞄准下一只怪物", Goal::Drag); break;
        case 3: show("瞄准长列，按住不放连续射击", Goal::Hold); break;
        case 4: show("敌人排成横队，逐个移弓击破"); break;
        case 5: show("怪潮来了，先打最靠近城墙的敌人"); break;
        }
        _lesson = 0;
    }
    const auto slot = static_cast<size_t>(type);
    if (!_introduced.test(slot))
    {
        _introduced.set(slot);
        if (type != MonsterType::Normal) show(monsterEntry(type).tactic);
    }
    if (flank && !_flanksSeen)
    {
        _flanksSeen = true;
        show("留意两侧，斜向来敌要提前拦截");
    }
}

void BattleTutorial::show(const char* text, Goal goal)
{
    _goal = goal;
    _text = text;
    _time = goal == Goal::Read ? 4.0f : 8.0f;
}

void BattleTutorial::dismiss()
{
    _text = "";
    _time = 0;
}

void BattleTutorial::shot(bool continuation)
{
    if (_goal == Goal::Hold && continuation) dismiss();
}

void BattleTutorial::dragged(float distance)
{
    if (_goal == Goal::Drag && distance >= 36.0f) dismiss();
}

void BattleTutorial::advance(float delta)
{
    if (_time > 0 && (_time -= delta) <= 0) dismiss();
}

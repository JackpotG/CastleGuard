#include "Battle/BattleTutorial.h"

#include "Battle/MonsterCatalog.h"

void BattleTutorial::begin(const std::vector<LevelConfig>& levels, size_t index, bool cleared)
{
    *this = {};
    if (index >= levels.size()) return;
    _visit = cleared ? Visit::Replay : Visit::First;
    if (cleared) return;  // 重守仍能看到破封结果，无须再扫描初遇顺序。
    const auto& id = levels[index].id;
    if (id == "c1-01") _lesson = 1;
    if (id == "c1-02") _lesson = 2;
    if (id == "c1-03") _lesson = 3;
    if (id == "c1-04") _lesson = 4;
    if (id == "c1-05") _lesson = 5;
    // 用手记的初遇顺序排除已遇到的敌人，战术提示在敌人实际出现时给出。
    const MonsterCatalog journal(levels);
    _flanksSeen = journal.firstFlankStage() && journal.firstFlankStage() <= index;
    for (bool bosses : {true, false})
        for (const auto& entry : journal.entries(bosses))
        {
            if (entry.stage <= 0) continue;
            if (size_t(entry.stage) <= index) _introduced.set(static_cast<size_t>(entry.type));
        }
}

void BattleTutorial::spawned(MonsterType type, bool flank)
{
    if (_visit != Visit::First) return;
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

void BattleTutorial::sealImpact(SealEvent event)
{
    if (_visit == Visit::Inactive) return;
    switch (event)
    {
    case SealEvent::None: return;
    case SealEvent::BlockedArrow:
        if (_sealWarned) return;
        _sealWarned = true;
        show(_visit == Visit::Replay ? "魔封挡下了箭" : "魔封挡下了箭 · 用伤害法术破封", Goal::Seal);
        break;
    case SealEvent::PlayerSpell: show("神明施法 · 魔封已破", Goal::Seal); break;
    case SealEvent::MachineSpell: show("守军施法 · 魔封已破", Goal::Seal); break;
    case SealEvent::Tower: show("魔法塔击碎了魔封", Goal::Seal); break;
    case SealEvent::Miracle: show("神迹驱散了魔封", Goal::Seal); break;
    }
}

void BattleTutorial::show(const char* text, Goal goal)
{
    _goal = goal;
    _text = text;
    _time = goal == Goal::Seal ? 2.4f : goal == Goal::Read ? 4.0f : 8.0f;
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
    if (_goal == Goal::Drag && distance >= dragThreshold) dismiss();
}

void BattleTutorial::advance(float delta)
{
    if (_time > 0 && (_time -= delta) <= 0) dismiss();
}

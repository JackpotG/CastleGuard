#include "Campaign/GuideProgress.h"

using T = GuideTarget;

void GuideProgress::restore(int saved, bool veteran)
{
    interrupt();
    _done = saved < 0 || saved > all ? (veteran ? all : 0) : saved;
}

bool GuideProgress::pending(Lesson lesson) const
{
    return lesson != Lesson::Count && !(_done & (1 << int(lesson)));
}

Lesson GuideProgress::cityLesson(int cleared) const
{
    if (cleared == 0 && pending(Lesson::Gate)) return Lesson::Gate;
    if (cleared >= 1 && pending(Lesson::Workshop)) return Lesson::Workshop;
    if (cleared >= 2 && pending(Lesson::Archive)) return Lesson::Archive;
    if (cleared >= 3 && pending(Lesson::Tower)) return Lesson::Tower;
    return Lesson::Count;
}

Lesson GuideProgress::battleLesson(int cleared, bool hasSpell, bool machine, bool miracle, bool automatic) const
{
    if (!automatic && pending(Lesson::Volley)) return Lesson::Volley;
    if (!automatic && cleared >= 1 && pending(Lesson::Sweep)) return Lesson::Sweep;
    if (!automatic && cleared >= 2 && hasSpell && pending(Lesson::Spell)) return Lesson::Spell;
    if (cleared >= 3 && pending(Lesson::Pause)) return Lesson::Pause;
    if (machine && pending(Lesson::Machine)) return Lesson::Machine;
    if (miracle && pending(Lesson::Miracle)) return Lesson::Miracle;
    return Lesson::Count;
}

void GuideProgress::start(Lesson lesson, bool fromSettlement)
{
    interrupt();
    if (!pending(lesson)) return;
    _lesson = lesson;
    switch (lesson)
    {
    case Lesson::Gate: _steps = {T::Gate}; break;
    case Lesson::Volley: _steps = {T::Hold}; break;
    case Lesson::Sweep: _steps = {T::Drag}; break;
    case Lesson::Spell: _steps = {T::SpellSlot,T::Cast}; break;
    case Lesson::Pause: _steps = {T::Pause,T::Resume}; break;
    case Lesson::Choices: _steps = {T::Choices}; break;
    case Lesson::Machine: _steps = {T::Auto}; break;
    case Lesson::Miracle: _steps = {T::Miracle}; break;
    case Lesson::Workshop:
        _steps = {T::Workshop,T::Strength,T::Price,T::Research,T::Fireball,T::Loadout,T::Defense,T::Wall,T::LeaveShop};
        break;
    case Lesson::Archive:
        _steps = {T::Archive,T::Enemy,T::Strike,T::Boss,T::Stories,T::LeaveBook};
        break;
    case Lesson::Tower:
        _steps = {T::Tower,T::Orders,T::Parts,T::Drive,T::Miracles,T::Pray,T::Report,T::LeaveTower,T::Fountain};
        break;
    case Lesson::Count: return;
    }
    if (fromSettlement) _steps.insert(_steps.begin(), T::Home);
}

GuideTarget GuideProgress::target() const
{
    return _step < _steps.size() ? _steps[_step] : T::None;
}

void GuideProgress::accept(GuideTarget result)
{
    if (active() && result == target() && ++_step == _steps.size()) skip(false);
}

void GuideProgress::skip(bool everything)
{
    if (_lesson != Lesson::Count)
        _done = everything ? all : _done | (1 << int(_lesson));
    interrupt();
}

void GuideProgress::interrupt()
{
    _steps.clear();
    _step = 0;
    _lesson = Lesson::Count;
}

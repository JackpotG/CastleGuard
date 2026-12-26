#pragma once

#include <cstddef>
#include <vector>

// 每课的编号是独立存档中的位序。新课追加在 Count 之前。
enum class Lesson
{
    Gate, Volley, Workshop, Sweep, Archive, Spell, Tower, Pause, Choices, Machine, Miracle, Count
};

enum class GuideTarget
{
    None, Gate, Hold, Drag, SpellSlot, Cast, Pause, Resume, Home, Choices, Auto, Miracle,
    Workshop, Strength, Price, Research, Fireball, Loadout, Defense, Wall, LeaveShop,
    Archive, Enemy, Strike, Boss, Stories, LeaveBook,
    Tower, Orders, Parts, Drive, Miracles, Pray, Report, LeaveTower, Fountain
};

class GuideProgress
{
public:
    static constexpr int all = (1 << int(Lesson::Count)) - 1;
    void restore(int saved, bool veteran);
    int saved() const { return _done; }
    bool pending(Lesson lesson) const;
    Lesson cityLesson(int cleared) const;
    Lesson battleLesson(int cleared, bool hasSpell, bool machine, bool miracle, bool automatic = false) const;
    void start(Lesson lesson, bool fromSettlement = false);
    GuideTarget target() const;
    bool active() const { return target() != GuideTarget::None; }
    Lesson lesson() const { return _lesson; }
    size_t number() const { return _step + 1; }
    size_t total() const { return _steps.size(); }
    void accept(GuideTarget result);
    void skip(bool everything);
    void interrupt();
private:
    int _done = 0;
    Lesson _lesson = Lesson::Count;
    std::vector<GuideTarget> _steps;
    size_t _step = 0;
};

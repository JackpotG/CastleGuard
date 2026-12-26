#include "Campaign/GuideProgress.h"
#include "doctest/doctest.h"

#include <tuple>

using T = GuideTarget;

TEST_SUITE("First watch")
{
    TEST_CASE("new players learn one gesture per outing and one facility per return")
    {
        GuideProgress guide;
        guide.restore(-1, false);
        CHECK(guide.cityLesson(0) == Lesson::Gate);
        guide.start(Lesson::Gate);
        guide.accept(T::Workshop);
        CHECK(guide.target() == T::Gate);
        guide.accept(T::Gate);
        CHECK_FALSE(guide.active());
        CHECK(guide.cityLesson(0) == Lesson::Count);
        for (auto [cleared, lesson, city] : {
            std::tuple{0, Lesson::Volley, Lesson::Workshop}, std::tuple{1, Lesson::Sweep, Lesson::Archive},
            std::tuple{2, Lesson::Spell, Lesson::Tower}, std::tuple{3, Lesson::Pause, Lesson::Count}})
        {
            REQUIRE(guide.battleLesson(cleared, true, true, true) == lesson);
            guide.start(lesson);
            const auto before = guide.saved();
            while (guide.active())
            {
                REQUIRE(guide.saved() == before);
                guide.accept(guide.target());
            }
            CHECK_FALSE(guide.pending(lesson));
            REQUIRE(guide.cityLesson(cleared+1) == city);
            if (city == Lesson::Count) break;
            guide.start(city, true);
            REQUIRE(guide.target() == T::Home);
            guide.accept(T::Home);
            const auto first = guide.target();
            guide.accept(first);
            guide.interrupt();
            CHECK(guide.pending(city));
            guide.start(city);
            CHECK(guide.target() == first);
            while (guide.active()) guide.accept(guide.target());
            CHECK_FALSE(guide.pending(city));
            const auto saved = guide.saved();
            guide.restore(saved, true);
            CHECK(guide.saved() == saved);
        }
        CHECK(guide.battleLesson(4, true, false, false) == Lesson::Count);
        CHECK(guide.battleLesson(4, true, true, false) == Lesson::Machine);
        CHECK(guide.battleLesson(4, true, false, true) == Lesson::Miracle);
    }

    TEST_CASE("legacy saves, skip, partial checkpoints, disabled spells and missing controls")
    {
        GuideProgress guide;
        guide.restore(-1, true);
        CHECK(guide.saved() == GuideProgress::all);
        guide.restore(GuideProgress::all + 1, false);
        CHECK(guide.saved() == 0);
        CHECK(guide.battleLesson(2, true, true, true, true) == Lesson::Machine);
        CHECK(guide.battleLesson(2, true, true, true, false) == Lesson::Volley);
        guide.start(Lesson::Volley);
        guide.skip(false);
        guide.start(Lesson::Sweep);
        guide.skip(false);
        CHECK(guide.battleLesson(2, false, false, false) == Lesson::Count);
        CHECK(guide.battleLesson(2, true, false, false) == Lesson::Spell);
        guide.start(Lesson::Spell);
        guide.accept(T::SpellSlot);
        REQUIRE(guide.target() == T::Cast);
        guide.interrupt();
        CHECK(guide.pending(Lesson::Spell));
        guide.start(Lesson::Choices);
        guide.skip(true);
        guide.restore(guide.saved(), false);
        CHECK(guide.cityLesson(0) == Lesson::Count);
        CHECK(guide.battleLesson(5, true, true, true) == Lesson::Count);
        guide.start(Lesson::Tower);
        CHECK_FALSE(guide.active());
    }
}

#include "Battle/MonsterAttack.h"
#include "Battle/MonsterBalance.h"
#include "Battle/MonsterParts.h"
#include "UI/IconSheet.h"
#include "UI/MonsterMotion.h"
#include "doctest/doctest.h"

#include <cmath>
#include <set>
#include <string_view>

namespace
{
bool uses(const MonsterPose& pose, std::string_view name)
{
    for (size_t i = 0; i < pose.count; ++i)
        if (pose.layers[i].frame == name) return true;
    return false;
}
}  // namespace

TEST_SUITE("MonsterAttack")
{
    TEST_CASE("contact, preferred standoff and fallback are separate from maximum range")
    {
        MonsterParameters params;
        params.attackRange = 0.f;
        auto reach = MonsterReach::resolve(params, 900, .5f, false);
        CHECK_FALSE(reach.permits(.01f));
        CHECK(reach.permits(0));
        CHECK_EQ(reach.travel(6.f), 6.f);
        params.attackRange = 450;
        params.stopRatioMin = .4f;
        params.stopRatioMax = .6f;
        reach = MonsterReach::resolve(params, 1000, 1, false);
        CHECK_EQ(reach.stop, 450.f);
        CHECK_FALSE(reach.permits(460.f));
        CHECK_EQ(reach.travel(463.f), 13.f);
        reach = MonsterReach::resolve(params, 1000, 0, true);
        CHECK_EQ(reach.stop, 400.f);
        CHECK(reach.permits(448.f));
        params.attackRange.reset();
        CHECK_EQ(MonsterReach::resolve(params, 1000, .5f, false).limit, 500.f);
    }

    TEST_CASE("normal must arrive and lift its claw before the first hit, knockback cancels that hit")
    {
        MonsterAttack attack;
        attack.reset(MonsterType::Normal, 1);
        CHECK_FALSE(attack.advance(2));
        CHECK(attack.cue(.05f).until < 0);
        attack.arrive();
        CHECK(attack.cue().until == doctest::Approx(.32f));
        CHECK_FALSE(attack.advance(.3f));
        CHECK_FALSE(attack.advance(0.f));
        attack.leaveRange();
        CHECK_FALSE(attack.advance(.1f));
        CHECK_EQ(attack.cue().strikes, 0);
        CHECK(attack.cue().until < 0);
        attack.arrive();
        CHECK_FALSE(attack.advance(.31f));
        CHECK(attack.advance(.011f));
        CHECK_EQ(attack.cue().strikes, 1);
        CHECK_FALSE(attack.advance(.99f));
        CHECK(attack.advance(.01f));
        CHECK_EQ(attack.cue().strikes, 2);
    }

    TEST_CASE("flying units suspend while charging and the lord fires a fan after a longer tell")
    {
        MonsterAttack attack;
        attack.reset(MonsterType::Flyer, 2);
        attack.arrive();
        CHECK_FALSE(attack.charging());
        CHECK_FALSE(attack.advance(2));
        CHECK(attack.charging());
        CHECK_FALSE(attack.advance(.49f));
        CHECK(attack.advance(.011f));
        CHECK_FALSE(attack.charging());
        attack.reset(MonsterType::Boss, 3);
        attack.arrive();
        CHECK(attack.charging());
        CHECK(attack.cue().until == doctest::Approx(1.2f));
        CHECK_FALSE(attack.advance(1.19f));
        CHECK(attack.advance(.02f));
        CHECK_FALSE(attack.advance(3.f));
        CHECK(attack.charging());
        attack.leaveRange();
        CHECK_FALSE(attack.charging());
        CHECK_FALSE(attack.advance(1.3f));
        CHECK_EQ(MonsterAttack::fanCount, 3);
        CHECK_EQ(MonsterAttack::fanOffset(0), -90.f);
        CHECK_EQ(MonsterAttack::fanOffset(1), 0.f);
        CHECK_EQ(MonsterAttack::fanOffset(2), 90.f);
    }

    TEST_CASE("the bomber can warn on approach but never produces a second timed hit")
    {
        MonsterAttack attack;
        attack.reset(MonsterType::Bomber, 1);
        CHECK_EQ(attack.cue(.32f).until, .32f);
        attack.arrive();
        CHECK_FALSE(attack.advance(10));
        CHECK_EQ(attack.cue().strikes, 0);
    }

    TEST_CASE("each current skill has an articulated pose with baked frames and finite transforms")
    {
        std::set<MonsterAction> actions;
        for (size_t i = 0; i < MonsterBalance::TYPE_COUNT; ++i)
        {
            const auto action = MonsterAttack::actionFor(static_cast<MonsterType>(i));
            CAPTURE(i);
            REQUIRE(action != MonsterAction::None);
            actions.insert(action);
            const auto lead = MonsterAttack::windup(action, 1.f);
            for (bool guarded : {false, true})
            {
                const auto idle = MonsterPose::sample({action}, guarded, false, 0, 350, .5f);
                bool moves = false;
                for (int frame = -25; frame <= 8; ++frame)
                {
                    const float t = frame * (frame < 0 ? lead / 25.f : .05f);
                    const AttackCue cue{action, t < 0 ? -t : -1.f, t < 0 ? -1.f : t, 1.f, t < 0 ? 0u : 1u};
                    const auto pose = MonsterPose::sample(cue, guarded, false, 11, 350, .5f);
                    REQUIRE(pose.count <= pose.layers.size());
                    if (pose.torso) CHECK(IconSheet::find(pose.torso) != nullptr);
                    if (pose.count != idle.count || pose.y != idle.y || pose.sx != idle.sx) moves = true;
                    for (size_t j = 0; j < pose.count; ++j)
                    {
                        const auto& joint = pose.layers[j];
                        REQUIRE(IconSheet::find(joint.frame) != nullptr);
                        CHECK(std::isfinite(joint.angle + joint.x + joint.y + joint.sx + joint.sy));
                        CHECK(joint.opacity > 0);
                        CHECK(joint.opacity <= 1);
                    }
                }
                CHECK(moves);
            }
        }
        CHECK_EQ(actions.size(), MonsterBalance::TYPE_COUNT);
    }

    TEST_CASE("the charging sigil stays behind the wings and both hands")
    {
        for (const auto action : {MonsterAction::WingBolt, MonsterAction::CrownVolley})
        {
            const auto pose = MonsterPose::sample({action, .19f, -1, 2, 0}, false, false, 0, 340, 0);
            CHECK(uses(pose, monster_parts::sigil));
            for (size_t j = 0; j < pose.count; ++j)
                if (pose.layers[j].frame == std::string_view(monster_parts::sigil)) CHECK(pose.layers[j].depth < 0);
        }
    }

    TEST_CASE("broken shields stay gone and the archer releases the arrow on the damage cue")
    {
        using namespace monster_parts;
        const auto pose = [](MonsterAction a, bool guarded, bool damaged, float until) {
            return MonsterPose::sample({a, until, until < 0 ? 0.f : -1.f, 1, 1}, guarded, damaged, 0, 350, 0);
        };
        CHECK(uses(pose(MonsterAction::Axe, true, false, .13f), buckler));
        CHECK(uses(pose(MonsterAction::Axe, true, true, .13f), cracked));
        CHECK_FALSE(uses(pose(MonsterAction::Axe, false, false, .13f), buckler));
        CHECK(uses(pose(MonsterAction::Seal, false, false, .13f), unsealed));
        CHECK(uses(pose(MonsterAction::Brand, true, false, .13f), ward));
        CHECK_FALSE(uses(pose(MonsterAction::Brand, false, false, .13f), ward));
        CHECK(uses(pose(MonsterAction::Brand, false, false, .13f), pendant));
        CHECK(uses(pose(MonsterAction::Shoot, false, false, .04f), shaft));
        CHECK_FALSE(uses(pose(MonsterAction::Shoot, false, false, -1.f), shaft));
    }
}

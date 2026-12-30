#include "Battle/ResearchSpell.h"
#include "Battle/CastleDefenseModel.h"
#include "Battle/SkillResources.h"
#include "Progression/ExperienceModel.h"
#include "doctest/doctest.h"
#include <limits>

TEST_SUITE("OriginalResearchBattle")
{
    TEST_CASE("mixed tiers coexist and equipping swaps distinct slots")
    {
        const std::vector<ResearchSpellId> learned{ResearchSpellId::Fireball, ResearchSpellId::GlacialSpike,
            ResearchSpellId::LightningStrike, ResearchSpellId::Armageddon};
        ResearchSpellLoadout loadout;
        loadout.restore({ResearchSpellId::Armageddon, ResearchSpellId::Armageddon, static_cast<ResearchSpellId>(99)}, learned);
        CHECK_EQ(loadout.slots()[0], ResearchSpellId::Armageddon);
        CHECK_EQ(loadout.slots()[1], ResearchSpellId::Fireball);
        CHECK_EQ(loadout.slots()[2], ResearchSpellId::GlacialSpike);
        CHECK(loadout.equip(ResearchSpellId::GlacialSpike, 0, learned));
        CHECK_EQ(loadout.slots()[2], ResearchSpellId::Armageddon);
        const auto before = loadout.slots();
        CHECK_FALSE(loadout.equip(ResearchSpellId::Ragnarok, 1, learned));
        CHECK_FALSE(loadout.equip(ResearchSpellId::Fireball, 3, learned));
        CHECK(loadout.slots() == before);
        loadout.restore(before, {ResearchSpellId::Fireball});
        CHECK_EQ(loadout.slots()[0], ResearchSpellId::None);
        CHECK_EQ(loadout.slots()[1], ResearchSpellId::Fireball);
        CHECK_EQ(loadout.slots()[2], ResearchSpellId::None);
    }
    TEST_CASE("delayed and repeated casts resolve independently then clear on restart")
    {
        ResearchSpellCasts casts;
        SpellLevel stats{100, 30, 80, 10, 2, 10, 3, .5f, .4f};
        REQUIRE(casts.schedule(ResearchSpellId::Meteor, stats, {4, 9}));
        CHECK(casts.advance(.39f).empty());
        auto hits = casts.advance(.02f);
        REQUIRE_EQ(hits.size(), 1);
        CHECK_EQ(hits[0].stats.damage, 100);
        CHECK_EQ(hits[0].position.x, 4);
        CHECK_EQ(casts.advance(1.1f).size(), 2);
        CHECK(casts.advance(5).empty());
        REQUIRE(casts.schedule(ResearchSpellId::Meteor, stats, {}));
        casts.clear();
        CHECK(casts.advance(3).empty());
        CHECK_FALSE(casts.schedule(ResearchSpellId::None, stats, {}));
    }
    TEST_CASE("poison changes attack cadence without slowing movement and statuses reset")
    {
        ResearchEnemyStatus status;
        status.poison(0, 3);
        CHECK_FALSE(status.poisoned());
        status.poison(.45f, 0);
        CHECK_FALSE(status.poisoned());
        status.poison(.45f, 3);
        CHECK(status.poisoned());
        CHECK_EQ(status.movementMultiplier(), 1);
        CHECK_EQ(status.attackMultiplier(), doctest::Approx(.55));
        status.poison(.1f, 1);
        CHECK_EQ(status.attackMultiplier(), doctest::Approx(.55));
        status.lightning(2);
        CHECK(status.shocked());
        CHECK_EQ(status.movementMultiplier(), .5f);
        CHECK_EQ(status.attackMultiplier(), .5f);
        status.freeze(1);
        CHECK_EQ(status.movementMultiplier(), 0);
        CHECK_EQ(status.attackMultiplier(), 0);
        status.advance(1.1f);
        CHECK_EQ(status.movementMultiplier(), .5f);
        status.advance(2);
        CHECK_FALSE(status.shocked());
        CHECK_EQ(status.attackMultiplier(), 1);
        status.burn(2.5f, 1);
        CHECK_EQ(status.advance(.2f), 0);
        CHECK_EQ(status.advance(.4f), 1);
        CHECK_EQ(status.advance(2), 1); // Burns only for its remaining duration.
        status.poison(.3f, 3); status.freeze(4); status.reset();
        CHECK_EQ(status.movementMultiplier(), 1);
        CHECK_EQ(status.advance(10), 0);
    }
    TEST_CASE("researched capacity and per-slot costs retain separate cooldowns")
    {
        SkillResources resources;
        resources.configure(340, {30,60,90,0}, {8,12,20,1}); resources.reset(0);
        CHECK_EQ(resources.mana(), 340);
        REQUIRE(resources.spend(2, 1));
        CHECK_EQ(resources.mana(), 250);
        CHECK_EQ(resources.cooldownRemaining(2), 20);
        CHECK_EQ(resources.availability(0, 1), SkillResources::Availability::Ready);
        CHECK_FALSE(resources.spend(2, 1));
        resources.advance(1, 0, false, false);
        CHECK_EQ(resources.mana(), 256);
        resources.configureLegacy(); resources.reset(0);
        CHECK_EQ(resources.mana(), 100);
        CHECK_EQ(resources.cooldownRemaining(2), 0);
    }
    TEST_CASE("tower flash times follow actual independent shots and end with reload")
    {
        CastleDefenseModel model;
        CastleDefenseStats stats;
        stats.towers = 2;
        model.reset(stats, {}, {10, 0});
        const std::vector<DefenseTarget> targets{{1, {0, 100}, 10}, {2, {5, 200}, 20}};
        model.advance(.1f, {});
        CHECK_FALSE(model.towerShotAge(0));
        model.advance(.1f, targets, 1);
        CHECK_FALSE(model.towerShotAge(0));
        REQUIRE(model.towerShotAge(1));
        CHECK(*model.towerShotAge(1) == 0);
        model.advance(.075f, targets);
        REQUIRE(model.towerShotAge(0));
        CHECK(*model.towerShotAge(0) == 0);
        CHECK(*model.towerShotAge(1) == doctest::Approx(.075f));
        model.advance(2, {});
        CHECK_FALSE(model.towerShotAge(0));
        CHECK_FALSE(model.towerShotAge(1));
        model.advance(.1f, targets);
        model.reset(stats, {}, {});
        CHECK_FALSE(model.towerShotAge(0));
        CHECK_FALSE(model.towerShotAge(1));
    }

    TEST_CASE("towers reserve distinct targets and deal single-target magic damage")
    {
        CastleDefenseModel model;
        CastleDefenseStats stats;
        stats.towers = 2;
        stats.boltSpeed = 1000;
        model.reset(stats, {}, {10, 0});
        const std::vector<DefenseTarget> targets{{1, {0, 10}, 10}, {2, {5, 20}, 20}, {3, {6, 20}, 21}};
        CHECK(model.advance(.1f, targets).empty());
        REQUIRE_EQ(model.bolts().size(), 2);
        CHECK_EQ(model.bolts()[0].target, 1);
        CHECK_EQ(model.bolts()[1].target, 2);
        const auto hits = model.advance(.1f, targets);
        REQUIRE_EQ(hits.size(), 2);
        CHECK_EQ(hits[0].id, 1);
        CHECK_EQ(hits[1].id, 2);
        for (const auto& hit : hits)
        {
            CHECK_EQ(hit.damage, 40);
            CHECK(hit.kind == DamageKind::Magic);
        }
        CHECK(model.advance(.1f, targets).empty());

        stats.boltSpeed = 10;
        stats.towerInterval = .1f;
        model.reset(stats, {}, {10, 0});
        const std::vector<DefenseTarget> oneTarget{{1, {0, 100}, 100}};
        CHECK(model.advance(.1f, oneTarget).empty());
        CHECK(model.advance(.1f, oneTarget).empty());
        REQUIRE_EQ(model.bolts().size(), 1);
        CHECK_EQ(model.bolts().front().target, 1);
    }
    TEST_CASE("orphaned tower bolt flies straight until a reachable forward target appears")
    {
        CastleDefenseModel model;
        CastleDefenseStats stats;
        stats.towers = 1;
        stats.boltSpeed = 100;
        stats.towerInterval = 60;
        stats.retargetWidth = 12;
        model.reset(stats, {}, {});
        const std::vector<DefenseTarget> initial{{1, {100, 0}, 100}};
        model.advance(.1f, initial);
        model.advance(.2f, initial);

        // Discard candidates behind the bolt, outside its path, or beyond its remaining range.
        const std::vector<DefenseTarget> unreachable{
            {2, {10, 0}, 10}, {3, {60, 20}, 60}, {4, {900, 0}, 900}};
        CHECK(model.advance(.2f, unreachable).empty());
        REQUIRE_EQ(model.bolts().size(), 1);
        CHECK_EQ(model.bolts().front().target, 0);
        CHECK_EQ(model.bolts().front().position.x, 40);
        CHECK_EQ(model.bolts().front().position.y, 0);
        auto reachable = unreachable;
        reachable.push_back({5, {70, 8}, 70});
        reachable.push_back({6, {80, 0}, 80});
        const auto hits = model.advance(.4f, reachable);
        REQUIRE_EQ(hits.size(), 1);
        CHECK_EQ(hits.front().id, 5);
        CHECK(model.bolts().empty());
    }
    TEST_CASE("tower bolts retain their heading when a target moves behind and expire after their range")
    {
        CastleDefenseModel model;
        CastleDefenseStats stats;
        stats.towers = 1;
        stats.boltSpeed = 100;
        stats.towerInterval = 60;
        model.reset(stats, {}, {});
        const std::vector<DefenseTarget> targets{{1, {50, 0}, 50}};
        model.advance(.1f, targets);
        model.advance(.3f, targets);
        CHECK(model.advance(.3f, {{1, {10, 0}, 10}}).empty());
        REQUIRE_EQ(model.bolts().size(), 1);
        CHECK_EQ(model.bolts().front().target, 0);
        CHECK_EQ(model.bolts().front().position.x, doctest::Approx(60));
        CHECK(model.advance(4, {}).empty());
        CHECK(model.bolts().empty());
    }
    TEST_CASE("retargeting keeps the other tower's active target reserved")
    {
        CastleDefenseModel model;
        CastleDefenseStats stats;
        stats.towers = 2;
        stats.boltSpeed = 100;
        stats.towerInterval = 60;
        model.reset(stats, {}, {});
        const DefenseTarget reserved{2, {110, 0}, 110};
        const DefenseTarget available{3, {140, 10}, 140};
        model.advance(.1f, {{1, {100, 0}, 100}, reserved, available});
        CHECK(model.advance(.2f, {reserved, available}).empty());
        REQUIRE_EQ(model.bolts().size(), 2);
        CHECK_EQ(model.bolts()[0].target, available.id);
        CHECK_EQ(model.bolts()[1].target, reserved.id);
    }
    TEST_CASE("lava affects ground targets in its band and preserves fractional damage")
    {
        CastleDefenseModel model; CastleDefenseStats stats;
        stats.lavaWidth=40; stats.lavaDamage=5; stats.lavaSlow=.5f;
        model.reset(stats, {}, {});
        const DefenseTarget inside{1,{0,20},20,true}, outside{2,{},41,true}, flying{3,{},20,false};
        CHECK_EQ(model.movementMultiplier(inside), .5f);
        CHECK_EQ(model.movementMultiplier(outside), 1);
        CHECK_EQ(model.movementMultiplier(flying), 1);
        CHECK(model.advance(.1f, {inside,outside,flying}).empty());
        const auto hits=model.advance(.1f, {inside,outside,flying});
        REQUIRE_EQ(hits.size(),1); CHECK_EQ(hits[0].damage,1); CHECK_EQ(hits[0].id,1);
        CHECK(hits[0].kind == DamageKind::Lava);
        model.reset({}, {}, {});
        CHECK(model.advance(10,{inside}).empty());
    }
    TEST_CASE("hunter experience uses cumulative level thresholds and saturates safely")
    {
        ExperienceModel xp(0, {10,20,100});
        CHECK_EQ(xp.grantBattle(10, true, .45f),174);
        CHECK_EQ(xp.level(),2); CHECK_EQ(xp.intoLevel(),74); CHECK_EQ(xp.nextLevelCost(),200);
        xp.grantBattle(13, false, 0);
        CHECK_EQ(xp.level(),3); CHECK_EQ(xp.intoLevel(),4);
        ExperienceModel capped(std::numeric_limits<int>::max()-1);
        CHECK_EQ(capped.grantBattle(100,true,1),1);
        CHECK_EQ(capped.grantBattle(100,true,1),0);
    }
}

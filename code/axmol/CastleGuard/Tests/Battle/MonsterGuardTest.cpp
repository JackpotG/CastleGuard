#include "Battle/BattleTutorial.h"
#include "Battle/CastleDefenseModel.h"
#include "Battle/MonsterCatalog.h"
#include "Battle/MonsterGuard.h"
#include "doctest/doctest.h"

#include <ostream>
#include <set>
#include <string_view>

TEST_SUITE("Monster guard and field journal")
{
    TEST_CASE("a buckler takes exactly the configured number of physical hits, including the breaking hit")
    {
        MonsterGuard guard;
        for (const int count : {1, 2, 7, 20})
        {
            guard.reset(MonsterType::Buckler, count);
            CHECK_FALSE(guard.needsMagic());
            CHECK_FALSE(guard.cracked());
            for (int left = count; left > 0; --left)
            {
                const auto hit = guard.intercept(DamageKind::Attack, false);
                CHECK(hit.kind == MonsterGuard::Kind::Wood);
                CHECK(hit.blocked);
                CHECK(hit.broken == (left == 1));
                CHECK_EQ(guard.remaining(), left - 1);
                CHECK(guard.cracked() == (left > 1));
                CHECK(guard.active() == (left > 1));
            }
            CHECK_FALSE(guard.intercept(DamageKind::Attack, false).blocked);
        }
    }

    TEST_CASE("spells pass a wooden shield without stripping it and recycled bodies do not inherit its damage")
    {
        MonsterGuard guard;
        guard.reset(MonsterType::Buckler, 2);
        CHECK(guard.intercept(DamageKind::Attack, false).blocked);
        for (auto kind : {DamageKind::Magic, DamageKind::Lava, DamageKind::Reflected})
            CHECK_FALSE(guard.intercept(kind, false).blocked);
        CHECK(guard.cracked());
        CHECK_EQ(guard.remaining(), 1);
        guard.reset(MonsterType::Normal, 20);
        CHECK_FALSE(guard.active());
        CHECK_FALSE(guard.cracked());
        CHECK_EQ(guard.remaining(), 0);
        guard.reset(MonsterType::Buckler, 2);
        CHECK_EQ(guard.remaining(), 2);
        CHECK_FALSE(guard.cracked());
    }

    TEST_CASE("the seal cannot be exhausted by arrows or wall reflection, a spell also hits its caster")
    {
        MonsterGuard guard;
        guard.reset(MonsterType::Shield, 2);
        for (int i = 0; i < 50; ++i)
        {
            const auto hit = guard.intercept(i % 2 ? DamageKind::Reflected : DamageKind::Attack, false);
            CHECK(hit.kind == MonsterGuard::Kind::Seal);
            CHECK(hit.blocked);
            CHECK_FALSE(hit.broken);
            CHECK(guard.needsMagic());
            CHECK_FALSE(guard.cracked());
        }
        CHECK(guard.intercept(DamageKind::Lava, false).blocked);
        CHECK(guard.active());
        const auto spell = guard.intercept(DamageKind::Magic, false);
        CHECK(spell.broken);
        CHECK_FALSE(spell.blocked);
        CHECK_FALSE(guard.needsMagic());
        CHECK_FALSE(guard.intercept(DamageKind::Attack, false).blocked);
        guard.reset(MonsterType::Shield, 0);
        CHECK(guard.intercept(DamageKind::Attack, true).broken);
        CHECK_FALSE(guard.active());
    }

    TEST_CASE("the one-use talisman still absorbs one hit of any damage kind")
    {
        MonsterGuard guard;
        for (const auto kind : {DamageKind::Magic, DamageKind::Attack, DamageKind::Reflected})
        {
            guard.reset(MonsterType::Aegis, 20);
            const auto hit = guard.intercept(kind, false);
            CHECK(hit.kind == MonsterGuard::Kind::Charm);
            CHECK(hit.blocked);
            CHECK(hit.broken);
            CHECK_FALSE(guard.intercept(kind, false).blocked);
        }
    }

    TEST_CASE("an assigned tower can choose a sealed target further from the wall and actually break the seal")
    {
        CastleDefenseModel model;
        CastleDefenseStats stats;
        stats.towers = 1;
        model.reset(stats, {0,0}, {100,0});
        const std::vector<DefenseTarget> enemies{{1,{0,10},10,true,1}, {2,{0,80},80,true,2}};
        model.advance(.01f, enemies);
        REQUIRE_EQ(model.bolts().size(), 1);
        CHECK_EQ(model.bolts().front().target, 2);
        const auto hits = model.advance(.30f, enemies);
        REQUIRE_EQ(hits.size(), 1);
        CHECK_EQ(hits.front().id, 2);
        MonsterGuard guard;
        guard.reset(MonsterType::Shield, 0);
        CHECK(guard.intercept(hits.front().kind, false).broken);
    }

    TEST_CASE("mixed waves, reordered chapters and unassigned types share one first encounter record")
    {
        std::vector<LevelConfig> stages(3);
        stages[0].name = "原野 · 石桥";
        stages[1].name = "城门";
        stages[0].waves.emplace_back().groups.emplace_back().types = {
            MonsterType::Fast, MonsterType::Buckler, MonsterType::Fast};
        stages[1].waves.emplace_back().groups.emplace_back().type = MonsterType::Boss;
        stages[2].waves = stages[0].waves;
        MonsterCatalog catalog(stages);
        REQUIRE(catalog.slot(false, 0, 1));
        CHECK(catalog.slot(false, 0, 1)->type == MonsterType::Buckler);
        CHECK_EQ(catalog.slot(false, 0, 1)->stage, 1);
        CHECK_EQ(catalog.slot(false, 0, 1)->place, "石桥");
        REQUIRE(catalog.slot(true, 0, 0));
        CHECK_EQ(catalog.slot(true, 0, 0)->stage, 2);
        CHECK_EQ(catalog.slot(true, 0, 0)->place, "城门");
        std::set<MonsterType> seen;
        for (bool bosses : {false, true})
        {
            for (auto& entry : catalog.entries(bosses))
            {
                CHECK_EQ(isBossMonster(entry.type), bosses);
                CHECK(seen.insert(entry.type).second);
                if (entry.type == MonsterType::Shield) CHECK_EQ(entry.stage, 0);
                const auto note = monsterEntry(entry.type);
                CHECK(*note.name);
                CHECK(*note.tactic);
                CHECK(*note.note);
                CHECK(monsterTypeFromString(monsterTypeId(entry.type)) == entry.type);
            }
            CHECK_FALSE(catalog.slot(bosses, catalog.pageCount(bosses), 0));
            CHECK_FALSE(catalog.slot(bosses, 0, MonsterCatalog::pageSize));
            CHECK_FALSE(catalog.slot(bosses, catalog.entries(bosses).size() / MonsterCatalog::pageSize,
                                     catalog.entries(bosses).size() % MonsterCatalog::pageSize));
        }
        CHECK_EQ(seen.size(), static_cast<size_t>(MonsterType::Count));
        BattleTutorial lesson;
        lesson.begin(stages, 1);
        CHECK_FALSE(*lesson.text());
        lesson.spawned(MonsterType::Boss, false);
        CHECK_EQ(std::string_view(lesson.tactic()), monsterEntry(MonsterType::Boss).tactic);
        lesson.begin(stages, 2);
        CHECK_FALSE(*lesson.text());
        lesson.spawned(MonsterType::Buckler, false);
        CHECK_FALSE(*lesson.text());
        lesson.spawned(MonsterType::Shield, false);
        CHECK_EQ(std::string_view(lesson.text()), monsterEntry(MonsterType::Shield).tactic);
    }
}

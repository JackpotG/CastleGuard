#include "Battle/BattleTutorial.h"
#include "Battle/MonsterGuard.h"
#include "Battle/ResearchSpell.h"
#include "Oath/OathBattle.h"
#include "UI/WatchReview.h"
#include "doctest/doctest.h"

using namespace oath;

namespace
{
std::vector<LevelConfig> stages()
{
    std::vector<LevelConfig> levels(2);
    levels[0].id = "flank";
    levels[1].id = "veil";
    return levels;
}
}

TEST_SUITE("Watch history")
{
    TEST_CASE("only a released volley counts and spell hits exclude denied hits and residual damage")
    {
        Battle b;
        auto& boss = b.boss;
        boss.advance(40);
        CHECK_FALSE(boss.snapshot());
        boss.spawn(12, 2);
        boss.advance(.25f);
        boss.spawn(14, 2);
        boss.volley(14);
        boss.hit(14, resolveCombatDamage(4, 4, 0, {}), true, true);
        boss.hit(12, resolveCombatDamage(100, 35, 0, {}, DamageKind::Magic, true), true, true);
        REQUIRE(boss.snapshot());
        CHECK(boss.snapshot()->firstVolleyMs == -1);
        CHECK(boss.snapshot()->spellHits == 0);
        boss.hit(12, resolveCombatDamage(100, 40, 0, {}), true, true);
        boss.advance(1.f);
        boss.volley(12);
        boss.advance(.25f);
        boss.volley(12);
        boss.hit(12, resolveCombatDamage(60, 40, 0, {}), true, false);
        boss.hit(12, resolveCombatDamage(20, 30, 0, {}), false, false);
        boss.advance(10);
        boss.volley(12);
        boss.hit(12, resolveCombatDamage(50, 100, 0, {}), true, true);
        const auto record = *boss.snapshot();
        CHECK(record.valid());
        CHECK(record.durationMs == 1500);
        CHECK(record.firstVolleyMs == 1250);
        CHECK(record.volleys == 2);
        CHECK(record.spellHits == 2);
        CHECK(record.defeated);
        CHECK_FALSE(record.lethalSpellAtFullHealth);
        boss.restartWave(3);
        CHECK(boss.snapshot()->defeated);
        boss.restartWave(2);
        CHECK_FALSE(boss.snapshot());
        boss.spawn(18, 2);
        boss.hit(12, resolveCombatDamage(2, 2, 0, {}), true, true);
        CHECK_FALSE(boss.snapshot()->defeated);
        b.begin({}, false, 0);
        CHECK_FALSE(b.boss.snapshot());
    }

    TEST_CASE("a lethal direct spell is distinct from a last hit or a surviving boss")
    {
        for (const bool full : {false, true})
        {
            BossEncounter boss;
            boss.spawn(7, 0);
            boss.advance(.375f);
            WatchEntry e;
            e.stats.boss = boss.snapshot();
            CHECK(watch_review::summary(e).find("仍在场") != std::string::npos);
            boss.hit(7, resolveCombatDamage(80, 90, 0, {}, DamageKind::Magic), true, full);
            e.stats.boss = boss.snapshot();
            REQUIRE(e.stats.boss);
            CHECK(e.stats.boss->lethalSpellAtFullHealth == full);
            CHECK(e.stats.boss->firstVolleyMs == -1);
            CHECK(e.stats.boss->spellHits == 1);
            CHECK(watch_review::summary(e).find("齐射前击破") != std::string::npos);
            e.stats.seals = 1;
            e.stats.blockedArrows = 30;
            CHECK(watch_review::summary(e) == "首领已破  ·  魔封挡下 30 支箭");
        }
    }

    TEST_CASE("optional boss detail round trips and damaged or legacy details never invent a kill")
    {
        Progress p;
        p.player = 7;
        WatchEntry entry;
        entry.level = "first";
        entry.stage = entry.wave = 1;
        entry.wall = 75;
        entry.stats.boss = BossRecord{625, -1, 0, 1, true, true};
        p.history.record(entry);
        entry.stats.boss.reset();
        p.history.record(entry);
        const auto saved = p.encode();
        Progress loaded;
        loaded.restore(saved);
        REQUIRE(loaded.history.entries().size() == 2);
        CHECK_FALSE(loaded.history.entries().front().stats.boss);
        REQUIRE(loaded.history.entries().back().stats.boss);
        CHECK(loaded.history.entries().back().stats.boss->lethalSpellAtFullHealth);
        CHECK(loaded.encode() == saved);
        for (const std::string field : {"\"firstVolleyMs\":-1", "\"durationMs\":625", "\"spellHits\":1",
                                        "\"defeated\":true", "\"volleys\":0"})
        {
            auto broken = saved;
            const auto pos = broken.find(field);
            REQUIRE(pos != std::string::npos);
            const auto key = field.substr(0,field.find(':')+1);
            broken.replace(pos,field.size(),key + (key == "\"durationMs\":" ? "null" : "2"));
            if (key == "\"spellHits\":") broken.replace(pos, key.size()+1, key+"0");
            loaded.restore(broken);
            REQUIRE(loaded.history.entries().size() == 2);
            CHECK_FALSE(loaded.history.entries().back().stats.boss);
            CHECK(loaded.history.entries().back().wall == 75);
        }
    }

    TEST_CASE("only first arrival of each runner counts, even after knockback")
    {
        Battle b;
        b.spawned(MonsterType::Fast);
        b.spawned(MonsterType::Normal);
        b.spawned(MonsterType::Fast);
        b.reachedWall(MonsterType::Fast, 16);
        b.reachedWall(MonsterType::Normal, 17);
        b.reachedWall(MonsterType::Fast, 16);
        CHECK(b.result.stats.runners == 2);
        CHECK(b.result.stats.reached == 1);
        b.reachedWall(MonsterType::Fast, 18);
        CHECK(b.result.stats.reached == 2);
        b.begin({}, false, 0);
        b.spawned(MonsterType::Fast);
        b.reachedWall(MonsterType::Fast, 16);
        CHECK(b.result.stats.runners == 1);
        CHECK(b.result.stats.reached == 1);
    }

    TEST_CASE("wooden bow priorities can split on the same contacts and a volley counts only once")
    {
        Progress p;
        REQUIRE(p.machine.promote());
        Battle b;
        b.engage(0);
        const std::vector<Contact> contacts{
            {1,MonsterType::Normal,{{120,0},{-55,0},110,13,false},120,30},
            {2,MonsterType::Fast,{{270,0},{-140,0},260,13,false},270,20}};
        const auto& s = b.result.stats;
        // 扫描、转向和等待期间不应把每一帧当作新一轮选敌。
        auto aim = [&](Policy policy, float reload) {
            return b.drive.advance(.02f,p.machine,policy,contacts,{},1,500,reload,false);
        };
        CHECK_FALSE(aim(Policy::Wall, .15f).release);
        CHECK(s.mixedVolleys == 0);
        auto near = aim(Policy::Wall, 0);
        REQUIRE(near.release);
        CHECK(near.id == 1);
        b.recordShot(3);
        b.recordTarget(near.id, contacts);
        CHECK(s.mixedVolleys == 1);
        CHECK(s.atRunners == 0);
        auto fast = aim(Policy::Fast, 0);
        REQUIRE(fast.release);
        CHECK(fast.id == 2);
        b.recordShot(3);
        b.recordTarget(fast.id, contacts);
        b.recordTarget(2, {contacts.back()});
        b.recordTarget(99, contacts);
        REQUIRE(b.takeOver(false));
        b.recordTarget(2, contacts);
        CHECK(s.machine.shots == 6);
        CHECK(s.mixedVolleys == 2);
        CHECK(s.atRunners == 1);
        b.spawned(MonsterType::Fast);
        EconomyModel wallet;
        SettlementSummary win{true, true};
        p.settle(wallet, win, 1, b.result, stages(), 2, {});
        Progress loaded;
        loaded.restore(p.encode());
        REQUIRE(loaded.history.entries().size() == 1);
        CHECK(loaded.history.entries().front().stats.atRunners == 1);
        CHECK(loaded.history.entries().front().stats.mixedVolleys == 2);
    }

    TEST_CASE("fast priority keeps a runner attacking the gate ahead of a distant runner")
    {
        Progress p;
        REQUIRE(p.machine.promote());
        Drive drive;
        drive.engage(0);
        const Contact moving{21,MonsterType::Fast,{{415,0},{-132,0},400,13,false},415,20};
        const Contact attacking{13,MonsterType::Fast,{{25,0},{0,0},0,13,false},15,20};
        const Contact soldier{17,MonsterType::Normal,{{85,0},{-70,0},65,13,false},85,20};
        const Contact bomber{18,MonsterType::Bomber,{{240,0},{-98,0},222,13,false},240,20};
        auto aim = [&](std::vector<Contact> contacts) {
            return drive.advance(.02f,p.machine,Policy::Fast,contacts,{},1,500,0,false).id;
        };
        CHECK(aim({moving, attacking}) == attacking.id);
        CHECK(aim({attacking, moving}) == attacking.id);
        CHECK(aim({soldier, attacking}) == attacking.id);
        CHECK(aim({soldier, moving}) == moving.id);
        // 场内没有快速怪时仍按当前速度和距离选敌。
        CHECK(aim({soldier, bomber}) == bomber.id);
    }

    TEST_CASE("arrows stay with the archer who released them when control changes in flight")
    {
        Battle b;
        b.engage(0);
        b.recordShot(3);
        REQUIRE(b.takeOver(false));
        b.recordShot(2);
        b.recordHit(CombatSource::Machine);
        b.engage(0);
        b.recordHit(CombatSource::Player);
        b.recordHit(CombatSource::Machine);
        const auto& s = b.result.stats;
        CHECK(s.machine.shots == 3);
        CHECK(s.machine.hits == 2);
        CHECK(s.player.shots == 2);
        CHECK(s.player.hits == 1);
        Progress p;
        p.machine.promote();
        p.orders.priority = Policy::Fast;
        EconomyModel bank;
        SettlementSummary win{true,true};
        p.settle(bank, win, 1, b.result, stages(), 2, {});
        CHECK(p.report.hits == 2);
        CHECK(p.report.shots == 3);
        const auto& row = p.history.entries().at(0);
        CHECK(row.control == Control::Shared);
        CHECK(row.policy == Policy::Fast);
        CHECK(row.tier == 1);
        CHECK(row.stats.player.hits == 1);
    }

    TEST_CASE("delayed spells and every pulse keep their caster")
    {
        ResearchSpellCasts casts;
        SpellLevel stats;
        stats.damage = 5;
        stats.pulses = 3;
        stats.pulseInterval = .3f;
        stats.castDelay = .2f;
        REQUIRE(casts.schedule(ResearchSpellId::ThunderStorm, stats, {}, CombatSource::Machine));
        stats.pulses = 1;
        stats.castDelay = 0;
        REQUIRE(casts.schedule(ResearchSpellId::Fireball, stats, {}));
        const auto first = casts.advance(.1f);
        REQUIRE(first.size() == 1);
        CHECK(first.front().source == CombatSource::Player);
        const auto rest = casts.advance(1);
        REQUIRE(rest.size() == 3);
        for (const auto& pulse : rest) CHECK(pulse.source == CombatSource::Machine);
    }

    TEST_CASE("ordinary arrows, towers, spells and miracles have distinct effects on a seal")
    {
        Battle b;
        MonsterGuard shield;
        for (auto source : {CombatSource::Player, CombatSource::Machine, CombatSource::Tower, CombatSource::Miracle})
        {
            b.spawned(MonsterType::Shield);
            shield.reset(MonsterType::Shield, 0);
            auto blocked = shield.intercept(DamageKind::Attack, false);
            REQUIRE(blocked.blocked);
            REQUIRE(blocked.seal == SealEvent::BlockedArrow);
            b.result.stats.sealImpact(blocked.seal);
            const bool mark = source == CombatSource::Miracle;
            auto broken = shield.intercept(mark ? DamageKind::Attack : DamageKind::Magic, mark,
                                           mark ? CombatSource::Machine : source);
            REQUIRE(broken.broken);
            b.result.stats.sealImpact(broken.seal);
            CHECK_FALSE(shield.intercept(DamageKind::Magic, false).broken);
        }
        const auto& s = b.result.stats;
        CHECK(s.seals == 4);
        CHECK(s.blockedArrows == 4);
        CHECK(s.broken() == 4);
        CHECK(s.playerSpells == 1);
        CHECK(s.machineSpells == 1);
        CHECK(s.tower == 1);
        CHECK(s.miracle == 1);
    }

    TEST_CASE("ordinary guards, reflected damage and lava are not arrow blocks or seal breaks")
    {
        MonsterGuard shield;
        shield.reset(MonsterType::Buckler, 1);
        CHECK(shield.intercept(DamageKind::Attack, false).seal == SealEvent::None);
        shield.reset(MonsterType::Aegis, 1);
        CHECK(shield.intercept(DamageKind::Magic, false).seal == SealEvent::None);
        shield.reset(MonsterType::Shield, 0);
        CHECK(shield.intercept(DamageKind::Reflected, false).seal == SealEvent::None);
        CHECK(shield.intercept(DamageKind::Lava, false, CombatSource::Tower).seal == SealEvent::None);
        CHECK(shield.needsMagic());
        CHECK(shield.intercept(DamageKind::Magic, false, CombatSource::Miracle).seal == SealEvent::Miracle);
        CHECK(shield.intercept(DamageKind::Magic, false, CombatSource::Tower).seal == SealEvent::None);
    }

    TEST_CASE("a sealed target warns once and a real break replaces the warning")
    {
        BattleTutorial tutorial;
        tutorial.begin(stages(), 0);
        tutorial.sealImpact(SealEvent::BlockedArrow);
        CHECK(std::string(tutorial.tactic(true)).find("魔封") != std::string::npos);
        tutorial.advance(3);
        tutorial.sealImpact(SealEvent::BlockedArrow);
        CHECK(std::string(tutorial.tactic(true)).empty());
        tutorial.sealImpact(SealEvent::Tower);
        CHECK(std::string(tutorial.tactic(false)).find("魔法塔") != std::string::npos);
        tutorial.advance(3);
        CHECK(std::string(tutorial.tactic(false)).empty());
    }

    TEST_CASE("a replay shows seal breaks without restarting lessons or first-encounter tips")
    {
        BattleTutorial tutorial;
        auto levels = stages();
        levels[0].id = "c1-01";
        tutorial.sealImpact(SealEvent::Tower);
        CHECK_FALSE(*tutorial.text());
        tutorial.begin(levels, 0, true);
        tutorial.spawned(MonsterType::Shield, true);
        CHECK_FALSE(*tutorial.text());
        tutorial.sealImpact(SealEvent::BlockedArrow);
        CHECK(std::string(tutorial.tactic(true)) == "魔封挡下了箭");
        tutorial.sealImpact(SealEvent::PlayerSpell);
        CHECK(std::string(tutorial.tactic(true)).find("神明施法") != std::string::npos);
        tutorial.sealImpact(SealEvent::MachineSpell);
        CHECK(std::string(tutorial.tactic(false)).find("守军施法") != std::string::npos);
        tutorial.sealImpact(SealEvent::Miracle);
        CHECK(std::string(tutorial.tactic(true)).find("神迹") != std::string::npos);
        tutorial.advance(2.5f);
        CHECK_FALSE(*tutorial.text());
        tutorial.begin(levels, 0);
        tutorial.spawned(MonsterType::Normal, false);
        CHECK(*tutorial.text());
    }

    TEST_CASE("only committed battles enter the history and a personal victory keeps the convoy receipt")
    {
        auto levels = stages();
        Progress p;
        p.player = 19;
        p.report.stage = 1;
        p.report.delivered = 77;
        p.orders.priority = Policy::Fast;
        EconomyModel bank(200);
        SettlementSummary pending, win{true,true};
        Outcome out;
        out.wall = 73;
        out.stats.player = {8,5};
        out.stats.runners = 2;
        out.stats.reached = 1;
        out.stats.seals = 2;
        out.stats.playerSpells = 1;
        out.stats.tower = 1;
        out.stats.blockedArrows = 4;
        p.settle(bank, pending, 2, out, levels, 2, {});
        CHECK(p.history.entries().empty());
        p.settle(bank, win, 2, out, levels, 2, {});
        CHECK(p.report.stage == 1);
        CHECK(p.report.delivered == 77);
        CHECK(bank.totalCoins() == 200);
        CHECK(p.history.entries().front().control == Control::Divine);
        CHECK(p.history.previous(0) == nullptr);
        std::swap(levels[0], levels[1]);
        p.settle(bank, win, 2, out, levels, 2, {});
        CHECK(p.history.previous(0) == nullptr);
        p.settle(bank, win, 1, out, levels, 2, {});
        Progress loaded;
        loaded.restore(p.encode());
        REQUIRE(loaded.encode() == p.encode());
        const auto* prev = loaded.history.previous(0);
        REQUIRE(prev);
        CHECK(prev->stage == 2);
        CHECK(prev->level == "veil");
        CHECK(prev->stats.tower == 1);
        CHECK(prev->stats.blockedArrows == 4);
        CHECK(prev->stats.player.hits == 5);
        CHECK(prev->stats.reached == 1);
        CHECK(loaded.history.previous(1) == nullptr);
        CHECK(loaded.history.previous(999) == nullptr);
    }

    TEST_CASE("a breach records the actual field setup before damage and a repeat keeps both snapshots")
    {
        Progress p;
        p.player = 330;
        REQUIRE(p.machine.promote());
        EconomyModel bank(100);
        Outcome out;
        out.delegated = true;
        out.stats.seals = 1;
        out.stats.machine.shots = out.stats.blockedArrows = 29;
        SettlementSummary loss{true,false}, win{true,true};
        p.settle(bank,loss,2,out,stages(),2,{});
        REQUIRE(p.machine.efficiency(Winch) < 100);
        CHECK(watch_review::summary(p.history.entries().front()).find("魔封挡下 29 支箭") != std::string::npos);
        out.towers = 1;
        out.wall = 100;
        out.stats.tower = 1;
        p.settle(bank,win,2,out,stages(),2,{});
        Progress loaded;
        loaded.restore(p.encode());
        REQUIRE(loaded.history.entries().size() == 2);
        const auto& latest = loaded.history.entries()[0];
        const auto* prior = loaded.history.previous(0);
        REQUIRE(prior);
        REQUIRE(prior->setup.has_value());
        REQUIRE(latest.setup.has_value());
        CHECK(prior->setup->towers == 0);
        CHECK(prior->setup->winchEfficiency == 100);
        CHECK(latest.setup->towers == 1);
        CHECK(latest.setup->winchEfficiency == p.machine.efficiency(Winch));
        CHECK(watch_review::summary(latest).find("魔法塔破封 1 次") != std::string::npos);
    }

    TEST_CASE("a late crisis descent is visible even when the wall crossed the threshold under manual control")
    {
        Battle battle;
        battle.engage(0);
        REQUIRE(battle.takeOver(false));
        CHECK(battle.result.control(true) == Control::Shared);
        // 玩家执弓时跌过警戒线。此后在低血时接回圣弓有危城演出，但不符合额外信仰条件。
        battle.engage(0);
        REQUIRE(battle.takeOver(true));
        CHECK_FALSE(battle.result.rescued);
        CHECK(battle.result.control(true) == Control::Rescue);
        battle.engage(0);
        REQUIRE(battle.takeOver(false));
        CHECK(battle.result.control(true) == Control::Rescue);
        CHECK_FALSE(battle.result.rescued);

        Progress p;
        p.player = 330;
        REQUIRE(p.machine.promote());
        p.rules.world = World::Independent;
        EconomyModel bank(100);
        SettlementSummary win{true,true};
        p.settle(bank,win,1,battle.result,stages(),2,{});
        Progress loaded;
        loaded.restore(p.encode());
        REQUIRE(loaded.history.entries().size() == 1);
        CHECK(loaded.history.entries().front().control == Control::Rescue);
        CHECK(loaded.faith.points == 0);
        battle.begin({}, false, 0);
        CHECK(battle.result.control(false) == Control::Divine);
    }

    TEST_CASE("manual, shared, rescued and automatic summaries reflect what happened in that battle")
    {
        Outcome out;
        CHECK(out.control(false) == Control::Divine);
        CHECK(out.control(true) == Control::Automatic);
        out.delegated = true;
        CHECK(out.control(false) == Control::Automatic);
        out.takeover = Takeover::Ordinary;
        CHECK(out.control(true) == Control::Shared);
        out.takeover = Takeover::Crisis;
        CHECK(out.control(true) == Control::Rescue);
        WatchEntry fast;
        fast.control = Control::Automatic;
        fast.policy = Policy::Fast;
        fast.stats.runners = 3;
        fast.stats.reached = 1;
        const auto text = watch_review::summary(fast);
        CHECK(text.find("优先高速") != std::string::npos);
        CHECK(text.find("1 只贴墙") != std::string::npos);
        fast.stats.seals = fast.stats.playerSpells = 2;
        CHECK(watch_review::summary(fast).find("神明施法破封 2 次") != std::string::npos);
    }

    TEST_CASE("history is bounded and corrupt entries cannot erase a different battle or a delivery")
    {
        Progress p;
        p.player = 123;
        p.report.delivered = 55;
        WatchEntry e;
        e.level = "flank";
        e.wave = 2;
        e.control = Control::Rescue;
        e.route = Order::Repeat;
        for (int n = 1; n <= 14; ++n)
        {
            e.stage = n;
            p.history.record(e);
        }
        REQUIRE(p.history.entries().size() == WatchHistory::capacity);
        CHECK(p.history.entries().front().stage == 14);
        CHECK(p.history.entries().back().stage == 5);
        auto save = p.encode();
        auto pos = save.find("\"reached\":0");
        REQUIRE(pos != std::string::npos);
        save.replace(pos, 11, "\"reached\":1");
        Progress loaded;
        loaded.restore(save);
        REQUIRE(loaded.history.entries().size() == WatchHistory::capacity - 1);
        CHECK(loaded.history.entries().front().stage == 13);
        CHECK(loaded.history.entries().front().control == Control::Rescue);
        CHECK(loaded.history.entries().front().route == Order::Repeat);
        CHECK(loaded.report.delivered == 55);
        loaded.restore(R"({"v":1,"player":12,"delivered":15,"hits":2,"shots":4})");
        CHECK(loaded.history.entries().empty());
        CHECK(loaded.report.delivered == 15);
        CHECK(loaded.report.hits == 2);
    }
}

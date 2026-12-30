#include "Battle/BowPose.h"
#include "Oath/OathBattle.h"
#include "Oath/ExpeditionClock.h"
#include "Battle/CastleDefenseModel.h"
#include "doctest/doctest.h"
#include <fstream>
#include <limits>
#include <cmath>
using namespace oath;

namespace
{
Progress installed(int tier)
{
    Progress p;
    p.player = 781;
    p.rules.autonomy = p.rules.casting = true;
    while (p.machine.tier < tier) p.machine.promote();
    return p;
}
std::vector<LevelConfig> campaign()
{
    std::vector<LevelConfig> v(3);
    v[0].id = "one"; v[1].id = "two"; v[2].id = "three";
    v[2].presence = Attendance::Boss;
    v[2].waves.resize(1);
    v[2].waves[0].groups.push_back({MonsterType::Boss,1});
    return v;
}
}

TEST_CASE("Oath rollout independently selects worlds, permissions and ritual from local identity")
{
    Rollout test;
    REQUIRE(test.parse(R"({"version":1,"worldWeights":[34,33,33],"ritualWeights":[33,33,34],"autonomyPercent":50,"castingPercent":50,"advancePercent":85,"repeatPercent":65,"deliveryInterval":5,"protectedCoins":300,"raidCap":80,"offlineMinutes":30})"));
    std::set<int> observed;
    for (int player = 1; player <= 2000; ++player)
    {
        const auto r = test.resolve(player);
        CHECK(r.world == test.resolve(player).world);
        observed.insert(8*int(r.world) + 4*r.autonomy + (r.casting ? 1+int(r.ritual) : 0));
    }
    CHECK(observed.size() == 24);
    CHECK_FALSE(test.parse("{}"));
    CHECK_FALSE(test.parse("[]"));
    CHECK(test.autonomy == 50);
}

TEST_CASE("Oath physical turn cannot snap and wood evaluates the current frame without locking or leading")
{
    auto p = installed(1);
    Drive d;
    d.engage(0);
    std::vector<Contact> enemies{{1,MonsterType::Fast,{{0,300},{200,0},400,13,false},20,50}};
    auto a = d.advance(.02f,p.machine,Policy::Wall,enemies,{},1,500,0,false);
    CHECK_FALSE(a.release);
    CHECK(d.heading() < .01f);
    enemies.push_back({2,MonsterType::Normal,{{300,0},{0,200},400,13,false},2,50});
    d.engage(0);
    a = d.advance(.02f,p.machine,Policy::Wall,enemies,{},1,500,0,false);
    CHECK(a.id == 2);
    CHECK(a.release);
    enemies[1].distance = 40;
    CHECK(d.advance(.02f,p.machine,Policy::Wall,enemies,{},1,500,0,false).id == 1);
    p.machine.promote();
    d.engage(0);
    d.advance(.02f,p.machine,Policy::Wall,enemies,{},1,500,0,false);
    enemies[1].distance = 2;
    CHECK(d.advance(.02f,p.machine,Policy::Wall,enemies,{},1,500,0,false).id == 1);
    const auto slow = ArrowAim::intercept({0,300},{100,0},400,1,400,0,3,1);
    const auto fast = ArrowAim::intercept({0,300},{100,0},400,1,900,0,3,1);
    CHECK(slow.x > fast.x);
    CHECK(slow.length() == doctest::Approx(BowPose::releaseReach + slow.x * 4));
    CHECK(ArrowAim::intercept({0,300},{100,0},10,1,400,.4f,3,1).x == doctest::Approx(10));
}

TEST_CASE("Oath machine progression preserves investment and dependent damage never charges twice")
{
    auto p = installed(2);
    EconomyModel coins(100);
    p.machine.levels[Ring] = 8;
    REQUIRE(p.machine.promote());
    CHECK(p.machine.levels[Ring] == 10);
    p.machine.damage[Ring] = 40;
    CHECK(p.machine.efficiency(Winch) == 80);
    CHECK_FALSE(p.act(Action::Repair,Winch,coins));
    p.machine.damage[Winch] = 30;
    CHECK(p.machine.efficiency(Winch) == 70);
    REQUIRE(p.act(Action::Repair,Ring,coins));
    CHECK(p.machine.efficiency(Winch) == 70);
    CHECK(coins.totalCoins() == 80);
    CHECK_FALSE(p.act(Action::Improve,Command,coins));
    CHECK_FALSE(p.act(Action::Learn,16,coins));
}

TEST_CASE("Oath ritual has a preparation barrier and takeover cannot refund sacrifice")
{
    auto p = installed(5);
    p.orders.cast = true;
    Battle b;
    b.engage(1);
    CHECK(b.rite.advance(.1f,p,0,0) < 0);
    CHECK_FALSE(b.rite.busyTower());
    CHECK(b.rite.advance(.1f,p,1,0) < 0);
    CHECK(b.rite.busyTower());
    CHECK(b.rite.advance(3,p,1,0) == 0);
    p.rules.ritual = Ritual::Sacrifice;
    for (int i=0;i<3;++i) b.rite.onKill();
    CHECK(b.rite.advance(.1f,p,0,1) < 0);
    CHECK(b.rite.strained());
    CHECK(b.takeOver(true));
    CHECK_FALSE(b.automatic);
    CHECK_FALSE(b.takeOver(true));
    CHECK(b.rite.advance(3,p,0,1) < 0);
    CHECK(b.rite.remaining() == 0);
    p.rules.casting = false;
    p.rules.ritual = Ritual::Channel;
    b.rite.advance(1,p,2,1);
    CHECK_FALSE(b.rite.busyTower());
}

TEST_CASE("Oath tower holds one muzzle and still updates its in-flight bolts")
{
    CastleDefenseModel model;
    model.reset({2}, {}, {});
    std::vector<DefenseTarget> targets{{1,{30,0},5,true},{2,{90,0},10,true,2}};
    model.advance(.01f,targets,1);
    REQUIRE(model.bolts().size() == 1);
    CHECK(model.bolts()[0].target == 2);
    CHECK(model.advance(.5f,targets,2).size() == 1);
}

TEST_CASE("Oath autonomous rewards deliver once, use stable ids and stop before a boss")
{
    auto p = installed(1);
    const auto levels = campaign();
    CampaignProgressionState state;
    EconomyModel bank(350);
    REQUIRE(p.start(Order::Advance,levels,1,state,100));
    CHECK(p.trip.regroupSeconds == 0);
    p.beginReturn(1000);
    Outcome out;
    out.gross = 100; out.nextMs = 225;
    SettlementSummary win{true,true,true};
    state.cleared.insert("one"); state.rewarded.insert("one");
    p.settle(bank,win,1,out,levels,2,state);
    CHECK(p.trip.level == "two");
    CHECK(p.trip.transit == 85);
    CHECK(p.trip.regroupSeconds == 30);
    CHECK(bank.totalCoins() == 350);
    Progress restored;
    restored.restore(p.encode());
    restored.rules = p.rules;
    CHECK(restored.encode() == p.encode());
    restored.beginReturn(1000);
    state.cleared.insert("two"); state.rewarded.insert("two");
    restored.settle(bank,win,2,out,levels,3,state);
    CHECK_FALSE(restored.trip.active());
    CHECK(restored.report.stop == Stop::Boss);
    CHECK(restored.report.stage == 3);
    CHECK(restored.report.wave == 0);
    CHECK(restored.report.requestsSummons(3, Attendance::Boss));
    CHECK_FALSE(restored.report.requestsSummons(3, Attendance::Story));
    REQUIRE_FALSE(restored.history.entries().empty());
    CHECK(restored.history.entries().front().stage == 2);
    CHECK(restored.history.entries().front().wave == out.wave);
    CHECK(restored.trip.regroupSeconds == 0);
    CHECK(bank.totalCoins() == 520);
    restored.stop(Stop::Manual,bank);
    CHECK(bank.totalCoins() == 520);
    CHECK_FALSE(restored.start(Order::Advance,levels,3,state,500));
    REQUIRE(restored.start(Order::Repeat,levels,3,state,500));
    CHECK(restored.trip.order == Order::Repeat);
    CHECK(restored.trip.level == "two");
    win.stageAdvanced = false;
    restored.settle(bank,win,2,out,levels,3,state);
    CHECK(restored.trip.transit == 65);
    SettlementSummary loss{true,false,false};
    restored.settle(bank,loss,2,out,levels,3,state);
    CHECK(restored.report.lost == 65);
    CHECK(restored.report.raided <= 44);
    CHECK(restored.report.stop == Stop::Breach);
    CHECK(restored.report.stage == 2);
    CHECK(restored.report.wave == out.wave);
    CHECK_FALSE(restored.trip.active());
    CHECK(bank.totalCoins() == 585 - restored.report.raided);
    CHECK(std::count_if(restored.machine.damage.begin(), restored.machine.damage.end(), [](int d){return d>0;}) == 1);
    const auto saved = restored.encode();
    restored.restore(saved);
    CHECK(restored.encode() == saved);
}

TEST_CASE("Only the machine guarding a free stage can leave the battlefield open from the city")
{
    for (bool dispatched : {false, true})
    {
        auto tower = installed(1);
        if (dispatched) REQUIRE(tower.start(Order::Advance, campaign(), 1, {}, 500));
        Battle battle;
        battle.begin(tower, false, 0);
        CHECK(battle.canReturnToCity(Attendance::Free) == dispatched);
        if (!dispatched) battle.engage(0);
        CHECK(battle.canReturnToCity(Attendance::Free));
        for (auto presence : {Attendance::Tutorial, Attendance::Story, Attendance::Boss})
            CHECK_FALSE(battle.canReturnToCity(presence));
        REQUIRE(battle.takeOver(false));
        CHECK_FALSE(battle.canReturnToCity(Attendance::Free));
        battle.engage(0);
        CHECK(battle.canReturnToCity(Attendance::Free));
        CHECK(tower.trip.active() == dispatched);
    }
}

TEST_CASE("A live machine handoff preserves the entire online run and does not start an expedition")
{
    for (bool victory : {false, true})
    {
        auto tower = installed(1);
        EconomyModel wallet(500, 2);
        wallet.startRun();
        Battle battle;
        battle.begin(tower, false, 0);
        REQUIRE(wallet.recordKill(15));
        battle.engage(0);
        REQUIRE(battle.canReturnToCity(Attendance::Free));
        REQUIRE(wallet.recordKill(12));
        battle.result.gross = wallet.runCoins();
        auto result = wallet.settle(victory, 4);
        tower.settle(wallet, result, 1, battle.result, campaign(), 2, {});
        CHECK(wallet.totalCoins() == 527);
        CHECK(wallet.totalCrystals() == (victory ? 6 : 2));
        CHECK(tower.report.delivered == 27);
        CHECK(tower.report.costs == 0);
        CHECK(tower.report.lost == 0);
        CHECK(tower.report.raided == 0);
        CHECK_FALSE(tower.trip.active());
        CHECK_FALSE(wallet.settle(victory, 4).committed);
    }
}

TEST_CASE("Online victories and breaches deliver full gold, only replay pays gathering costs")
{
    for (const auto offline : {false, true})
    for (const auto first : {false, true})
    for (const auto victory : {false, true})
    for (const auto gross : {0, 1, 100, 2000000000})
    {
        auto p = installed(2);
        EconomyModel bank;
        CampaignProgressionState state;
        const auto levels = campaign();
        if (!first) state.cleared.insert("one");
        REQUIRE(p.start(first ? Order::Advance : Order::Repeat, levels, first ? 1 : 2, state, 100, 1));
        if (offline) p.beginReturn(1000);
        Outcome out;
        out.gross = gross;
        out.nextMs = 500;
        out.delegated = true;
        SettlementSummary run{true, victory, first && victory};
        state.cleared.insert("one");
        state.rewarded.insert("one");
        p.settle(bank,run,1,out,levels,2,state);
        const int rate = !offline ? 100 : first && victory ? 85 : 65;
        const int gathered = int(int64_t(gross) * rate / 100);
        CHECK(p.report.gathered == gathered);
        CHECK(p.report.costs == gross - gathered);
        CHECK(p.report.lost == (offline && !victory ? gathered / 2 : 0));
        CHECK(bank.totalCoins() + p.trip.transit == gathered - p.report.lost);
        if (!offline)
        {
            CHECK(bank.totalCoins() == gross);
            CHECK(p.report.raided == 0);
            CHECK(p.trip.transit == 0);
        }
    }
}

TEST_CASE("A dry breach risks the existing convoy but never the warehouse")
{
    const auto levels = campaign();
    for (int gross : {0, 100})
    for (int cargo : {0, 41})
    {
        auto p = installed(1);
        p.player = 1;
        p.rules.tuning.raidChance = 100;
        EconomyModel bank(500);
        REQUIRE(p.start(Order::Advance,levels,1,{},100));
        p.trip.transit = p.report.gathered = cargo;
        p.beginReturn(1000);
        Outcome out;
        out.gross = gross;
        SettlementSummary loss{true,false,false};
        p.settle(bank,loss,1,out,levels,1,{});
        const int collected = cargo + gross * 65 / 100;
        CHECK(p.report.costs == gross * 35 / 100);
        CHECK(p.report.lost == collected / 2);
        CHECK(p.report.delivered == collected - collected / 2);
        CHECK(p.report.raided == (gross ? 40 : 0));
        CHECK(p.report.netCoins() == bank.totalCoins() - 500);
        CHECK(p.rolls == 2);
        CHECK_FALSE(p.trip.active());
        Progress restored;
        restored.restore(p.encode());
        restored.stop(Stop::Breach,bank);
        CHECK(restored.report.netCoins() == bank.totalCoins() - 500);
    }
}

TEST_CASE("A convoy can carry multiple large battles across restart before loss and the wallet cap")
{
    auto p = installed(1);
    EconomyModel bank;
    CampaignProgressionState state;
    state.cleared.insert("one");
    state.rewarded.insert("one");
    const auto levels = campaign();
    REQUIRE(p.start(Order::Repeat,levels,2,state,100,1));
    p.beginReturn(1000);
    Outcome out;
    out.nextMs = 200;
    out.gross = 2000000000;
    SettlementSummary win{true,true,false};
    for (int i = 0; i < 4; ++i)
    {
        const auto before = p.report.costs;
        p.settle(bank,win,1,out,levels,2,state);
        p.journal.record({0,Stop::None,1,1,0,0,p.trip.transit,p.report.costs - before});
    }
    CHECK(bank.totalCoins() == 0);
    Progress restored;
    restored.restore(p.encode());
    restored.rules = p.rules;
    CHECK(restored.report.gathered == 5200000000LL);
    CHECK(restored.report.costs == 2800000000LL);
    CHECK(restored.trip.transit == 5200000000LL);
    REQUIRE(restored.journal.pending());
    CHECK(restored.journal.entries().front().transit == restored.trip.transit);
    CHECK(restored.journal.entries().front().costs == restored.report.costs);
    restored.beginReturn(1500);
    SettlementSummary loss{true,false,false};
    restored.settle(bank,loss,1,{},levels,2,state);
    CHECK(restored.report.lost == 2600000000LL);
    CHECK(restored.report.delivered == std::numeric_limits<int>::max());
    CHECK(bank.totalCoins() == restored.report.netCoins());
    CHECK(restored.trip.transit == 0);
}

TEST_CASE("First clear by targeted order and subsequent live takeover use their own rates")
{
    auto p = installed(1);
    const auto levels = campaign();
    CampaignProgressionState state;
    EconomyModel bank(500);
    p.rules.advancePercent = 99;
    p.rules.repeatPercent = 60;
    REQUIRE(p.start(Order::Repeat,levels,1,state,100,1));
    p.beginReturn(1000);
    Outcome out;
    out.gross = 100;
    out.nextMs = 500;
    SettlementSummary run{};
    p.settle(bank,run,1,out,levels,1,state);
    CHECK(p.trip.transit == 0);
    state.cleared.insert("one");
    state.rewarded.insert("one");
    run = {true,true,true};
    p.settle(bank,run,1,out,levels,2,state);
    CHECK(p.trip.transit == 99);
    run.stageAdvanced = false;
    p.settle(bank,run,1,out,levels,2,state);
    CHECK(p.trip.transit == 159);
    CHECK(bank.totalCoins() == 500);
    p.finishReturn(bank,1);
    out.takeover = Takeover::Ordinary;
    out.nextMs = 0;
    p.settle(bank,run,1,out,levels,2,state);
    CHECK(p.report.stop == Stop::Takeover);
    CHECK(p.report.costs == 41);
    CHECK(p.report.delivered == 259);
    CHECK(p.trip.transit == 0);
    p.stop(Stop::Manual,bank);
    CHECK(bank.totalCoins() == 759);
}

TEST_CASE("Delivery at the wallet limit records only the coins that fit")
{
    auto p = installed(1);
    EconomyModel bank(std::numeric_limits<int>::max()-3);
    p.trip.transit = 10;
    CHECK(p.deliver(bank) == 3);
    CHECK(p.report.delivered == 3);
    CHECK(p.trip.transit == 0);
    CHECK(bank.totalCoins() == std::numeric_limits<int>::max());
}

TEST_CASE("Return lights extend the offline limit without equipping or displacing combat miracles")
{
    auto p = installed(2);
    p.rules.returnNodeMinutes = 15;
    EconomyModel bank(10000);
    p.faith.points = 1000;
    REQUIRE(p.act(Action::Offer,2,bank));
    REQUIRE(p.act(Action::Learn,8,bank));
    REQUIRE(p.act(Action::Offer,3,bank));
    CHECK(p.offlineMinutes() == 30);
    for (int n = 0; n < 4; ++n)
    {
        REQUIRE(p.act(Action::Learn,12+n,bank));
        CHECK(p.offlineMinutes() == 30 + (n+1)*15);
        CHECK(p.faith.selected == 2);
        CHECK(p.faith.hasCombatMiracle());
        CHECK(p.faith.canRecallCargo() == (n == 3));
        CHECK_FALSE(p.act(Action::Select,Faith::ReturnBranch,bank));
        CHECK(p.faith.selected == 2);
    }
    REQUIRE(p.act(Action::Offer,0,bank));
    REQUIRE(p.act(Action::Learn,0,bank));
    CHECK(p.faith.selected == 0);
    REQUIRE(p.act(Action::Select,2,bank));
    Progress saved;
    saved.restore(p.encode());
    saved.rules = p.rules;
    CHECK(saved.faith.selected == 2);
    CHECK(saved.faith.canRecallCargo());
    CHECK(saved.offlineMinutes() == 90);
}

TEST_CASE("Legacy return selection migrates to a learned combat branch and preserves the expedition")
{
    Progress p;
    p.restore(R"({"v":1,"player":781,"offered":14,"selected":3,"tree":[0,3,7,15],"faith":36,"order":1,"level":"one","start":200,"transit":41})");
    CHECK(p.faith.hasCombatMiracle());
    CHECK(p.faith.selected == 1);
    CHECK(p.faith.tree[Faith::ReturnBranch] == 15);
    CHECK(p.faith.points == 36);
    CHECK(p.trip.transit == 41);
    CHECK(p.trip.active());
    Progress reloaded;
    reloaded.restore(p.encode());
    CHECK(reloaded.faith.selected == 1);
    CHECK(reloaded.faith.tree == p.faith.tree);
    CHECK(reloaded.trip.transit == 41);

    p.restore(R"({"v":1,"player":781,"offered":8,"selected":3,"tree":[0,0,0,15]})");
    CHECK(p.faith.selected == 0);
    CHECK_FALSE(p.faith.hasCombatMiracle());
    CHECK(p.faith.canRecallCargo());
    Miracles m;
    for (int invalid : {0, Faith::ReturnBranch, -1, BRANCHES})
    {
        p.faith.selected = invalid;
        CHECK_FALSE(p.faith.hasCombatMiracle());
        CHECK(m.invoke(p.faith,1,100,100) == Miracles::Effect::None);
        CHECK_FALSE(m.used());
    }
    p.faith.selected = 0;
    p.faith.tree[0] = 15;
    REQUIRE(m.invoke(p.faith,1,100,100) == Miracles::Effect::Slow);
    p.faith.selected = Faith::ReturnBranch;
    CHECK(m.invoke(p.faith,1,100,100) == Miracles::Effect::None);
    CHECK(m.followUp());
}

TEST_CASE("Learned return protection applies offline with any combat selection or none")
{
    for (int selected : {-1,0,1,2})
    for (int nodes : {0,1,3,5,7,15})
    {
        CAPTURE(selected);
        CAPTURE(nodes);
        auto p = installed(2);
        p.rules.tuning.raidChance = 100;
        p.faith.tree[Faith::ReturnBranch] = nodes;
        if (selected >= 0)
        {
            p.faith.tree[selected] = 1;
            p.faith.selected = selected;
        }
        auto levels = campaign();
        CampaignProgressionState state;
        EconomyModel bank(650);
        REQUIRE(p.start(Order::Advance,levels,1,state,100));
        p.beginReturn(5000);
        Outcome out;
        out.gross = 100;
        SettlementSummary loss{true,false,false};
        p.settle(bank,loss,1,out,levels,1,state);
        const int lost = (nodes & 2) ? 13 : (nodes & 1) ? 21 : 32;
        const int raided = (nodes & 4) ? 10 : 70;
        CHECK(p.report.lost == lost);
        CHECK(p.report.raided == raided);
        CHECK(bank.totalCoins() == 650 - raided + 65 - lost);
    }
}

TEST_CASE("Cargo recall deposits only previous winnings, keeps dispatch and cannot pay twice")
{
    auto p = installed(1);
    EconomyModel bank(150);
    REQUIRE(p.start(Order::Advance,campaign(),1,{},100));
    bank.startRun();
    REQUIRE(bank.recordKill(7));
    p.faith.tree[Faith::ReturnBranch] = 15;
    p.trip.transit = 41;
    p.trip.trips = 2;
    p.report.delivered = 23;
    REQUIRE(p.canRecallCargo());
    CHECK(p.recallCargo(bank) == 41);
    CHECK_FALSE(p.canRecallCargo());
    CHECK(p.recallCargo(bank) == -1);
    CHECK(p.report.delivered == 64);
    CHECK(p.trip.active());
    CHECK(p.trip.level == "one");
    CHECK(p.trip.startMs == 100);
    CHECK(p.trip.transit == 0);
    CHECK(p.trip.trips == 0);
    CHECK(bank.totalCoins() == 191);
    CHECK(bank.runActive());
    CHECK(bank.runCoins() == 7);
    CHECK_FALSE(p.faith.hasCombatMiracle());
}

TEST_CASE("Cargo recall requires its capstone and a live dispatch with no pending offline return")
{
    auto p = installed(1);
    EconomyModel bank(10);
    REQUIRE(p.start(Order::Advance,campaign(),1,{},100));
    p.faith.tree[Faith::ReturnBranch] = 15;
    p.trip.transit = 7;
    SUBCASE("unlearned") { p.faith.tree[Faith::ReturnBranch] = 7; }
    SUBCASE("disabled") { p.rules.autonomy = false; }
    SUBCASE("not dispatched") { p.trip.order = Order::Rest; }
    SUBCASE("player has taken over") { p.trip.startMs = 0; }
    SUBCASE("processing offline battles") { p.beginReturn(1300); }
    SUBCASE("unread report")
    {
        p.beginReturn(1300);
        p.journal.record({0,Stop::None,1,1});
        p.finishReturn(bank,1);
        REQUIRE(p.journal.pending());
    }
    CHECK_FALSE(p.canRecallCargo());
    CHECK(p.recallCargo(bank) == -1);
    CHECK(p.trip.transit == 7);
    CHECK(p.report.delivered == 0);
    CHECK(bank.totalCoins() == 10);
}

TEST_CASE("A short absence resumes at full rate and exact deadline on a partial run produces no win")
{
    auto p = installed(1);
    auto levels = campaign();
    CampaignProgressionState state;
    EconomyModel bank;
    REQUIRE(p.start(Order::Advance,levels,1,state,100));
    p.beginReturn(50);
    CHECK_FALSE(p.journal.catchingUp());
    p.beginReturn(1200);
    bank.startRun();
    p.finishReturn(bank,1);
    REQUIRE(p.trip.active());
    CHECK(bank.runActive());
    CHECK_FALSE(p.journal.pending());
    p.beginReturn(1200 + 30*60000);
    bank.recordKill(30);
    p.finishReturn(bank,1);
    CHECK_FALSE(bank.runActive());
    CHECK_FALSE(p.trip.active());
    CHECK(bank.totalCoins() == 0);
    REQUIRE(p.journal.pending());
    CHECK(p.journal.entries().front().wins == 0);
    CHECK(p.journal.entries().front().stop == Stop::Vigil);
}

TEST_CASE("The offline budget starts at departure, survives restart and counts completed stages only")
{
    auto p = installed(1);
    p.rules.offlineMinutes = 1;
    auto levels = campaign();
    CampaignProgressionState state;
    EconomyModel bank(200);
    REQUIRE(p.start(Order::Advance,levels,1,state,100));
    p.trip.absentSince = 2000;
    p.beginReturn(61999);
    CHECK_FALSE(p.journal.capped());
    p.beginReturn(62000);
    CHECK(p.journal.capped());
    CHECK(p.journal.until() == 62000);
    state.cleared.insert("one");
    state.rewarded.insert("one");
    Outcome out;
    out.gross = 100;
    out.nextMs = 39000;
    SettlementSummary win{true,true,true};
    p.settle(bank,win,1,out,levels,2,state);
    p.journal.record({0,Stop::None,1,1,0,0,p.trip.transit});
    Progress resumed;
    resumed.restore(p.encode());
    resumed.rules = p.rules;
    resumed.beginReturn(99000);
    REQUIRE(resumed.journal.capped());
    CHECK(resumed.journal.until() == 62000);
    bank.startRun();
    REQUIRE(bank.recordKill(55));
    resumed.finishReturn(bank,2);
    CHECK_FALSE(bank.runActive());
    CHECK_FALSE(resumed.trip.active());
    CHECK(resumed.report.stop == Stop::Vigil);
    CHECK(resumed.report.wins == 1);
    CHECK(bank.totalCoins() == 285);
    resumed.finishReturn(bank,2);
    resumed.restore(resumed.encode());
    resumed.rules = p.rules;
    REQUIRE(resumed.journal.pending());
    REQUIRE(resumed.journal.entries().size() == 1);
    const auto& receipt = resumed.journal.entries().front();
    CHECK(receipt.returnedAt == 99000);
    CHECK(receipt.stop == Stop::Vigil);
    CHECK(receipt.wins == 1);
    CHECK(receipt.delivered == 85);
    CHECK(receipt.transit == 0);
    CHECK(bank.totalCoins() == 285);
    CHECK(resumed.start(Order::Advance,levels,2,state,100000));
}

TEST_CASE("Reaching a configured scene before the deadline preserves its summons")
{
    auto p = installed(1);
    EconomyModel bank;
    auto levels = campaign();
    levels[1].presence = Attendance::Story;
    CampaignProgressionState state;
    REQUIRE(p.start(Order::Advance,levels,1,state,100));
    p.beginReturn(3000000);
    REQUIRE(p.journal.capped());
    state.cleared.insert("one");
    state.rewarded.insert("one");
    Outcome out;
    out.nextMs = 10000;
    SettlementSummary win{true,true,true};
    p.settle(bank,win,1,out,levels,2,state);
    p.finishReturn(bank,1);
    CHECK(p.report.stop == Stop::Story);
    CHECK_FALSE(p.trip.active());
}

TEST_CASE("A successful dispatch latches the same regroup duration online and offline")
{
    const auto levels = campaign();
    CampaignProgressionState state;
    state.cleared.insert("one");
    for (bool offline : {false, true})
    for (int seconds : {0, 30, 75, 3600})
    {
        EconomyModel bank;
        auto p = installed(1);
        p.rules.regroupSeconds = seconds;
        REQUIRE(p.start(Order::Repeat, levels, 2, state, 1000, 1));
        CHECK(p.trip.regroupSeconds == 0);
        if (offline) p.beginReturn(22000);
        SettlementSummary win{true,true,false};
        Outcome out;
        out.nextMs = 16000;
        out.gross = 100;
        p.settle(bank, win, 1, out, levels, 2, state);
        CHECK(p.report.wins == 1);
        CHECK(p.report.gathered == (offline ? 65 : 100));
        Progress restored;
        restored.restore(p.encode());
        CHECK(restored.trip.startMs == 16000);
        CHECK(restored.trip.regroupSeconds == seconds);
        ExpeditionClock clock;
        clock.resume(restored.trip.startMs, 22000, restored.trip.regroupSeconds);
        clock.finishRegroup(22000);
        CHECK(clock.remainingSeconds() == std::max(0, seconds - 6));
        CHECK(clock.steps(22000) == (seconds ? 0 : 64));
        p.stop(Stop::Manual,bank);
        CHECK(p.trip.regroupSeconds == 0);
    }
}

TEST_CASE("Regroup spends wall time but cannot spawn or advance a monster early")
{
    ExpeditionClock clock;
    clock.resume(1000, 12001, 30);
    CHECK_FALSE(clock.finishRegroup(12001));
    CHECK(clock.remainingSeconds() == 19);
    CHECK_FALSE(clock.finishRegroup(500));
    CHECK(clock.cursor() == 12001);
    clock.postpone(5000);
    CHECK_FALSE(clock.finishRegroup(35999));
    CHECK(clock.remainingSeconds() == 1);
    CHECK(clock.steps(36025) == 0);
    CHECK(clock.finishRegroup(37000));
    CHECK(clock.cursor() == 36000);
    CHECK(clock.steps(36024) == 0);
    CHECK(clock.steps(37000) == 40);
    for (int i=0; i<40; ++i) clock.tick();
    CHECK(clock.elapsedSeconds() == 1);
    CHECK_FALSE(clock.finishRegroup(39000));
    CHECK(clock.cursor() == 37000);
}

TEST_CASE("Regroup is optional in older tuning files and rejects invalid delays")
{
    const std::string base = R"({"version":1,"worldWeights":[34,33,33],"ritualWeights":[33,33,34],"autonomyPercent":50,"castingPercent":50,"advancePercent":85,"repeatPercent":65,"deliveryInterval":5,"protectedCoins":300,"raidCap":80,"offlineMinutes":30)";
    Rollout rollout;
    REQUIRE(rollout.parse(base + "}"));
    CHECK(rollout.resolve(42).regroupSeconds == 30);
    for (const char* invalid : {"true", "-1", "3601", "0.5"})
        CHECK_FALSE(rollout.parse(base + R"(,"regroupSeconds":)" + invalid + "}"));
    REQUIRE(rollout.parse(base + R"(,"regroupSeconds":0})"));
    CHECK(rollout.resolve(42).regroupSeconds == 0);
}

TEST_CASE("Oath offline clock caps each frame, respects rollback and never double consumes a tick")
{
    ExpeditionClock clock;
    CHECK_FALSE(clock.wake());
    clock.suspend();
    clock.suspend();
    CHECK(clock.suspended());
    CHECK(clock.wake());
    CHECK_FALSE(clock.wake());
    clock.resume(240000,300000);
    CHECK(clock.cursor() == 240000);
    CHECK(clock.steps(300000) == 64);
    CHECK(clock.steps(1) == 0);
    CHECK(clock.steps(240025) == 1);
    clock.tick();
    CHECK(clock.steps(240025) == 0);
    clock.resume(400000,300000);
    CHECK(clock.steps(300000) == 0);
}

TEST_CASE("Oath faith economies differ, active miracles have a separate per-battle budget")
{
    auto p = installed(1);
    EconomyModel bank(100);
    auto& f = p.faith;
    CHECK(f.reward(World::Independent,false,false,false,true) == 0);
    CHECK(f.prayers == 0);
    CHECK(f.reward(World::Symbiosis,false,false,false,true) == 1);
    CHECK(p.act(Action::Pray,0,bank));
    CHECK_FALSE(p.act(Action::Pray,0,bank));
    CHECK_FALSE(p.act(Action::Learn,0,bank));
    CHECK(p.act(Action::Offer,0,bank));
    CHECK(p.act(Action::Learn,0,bank));
    CHECK_FALSE(p.act(Action::Learn,3,bank));
    p.rules.world = World::Branch;
    REQUIRE(p.act(Action::ChangePath,0,bank));
    CHECK(p.price(Action::Promote) == 20);
    Miracles m;
    using Effect = Miracles::Effect;
    f.tree.fill(15);
    CHECK(m.invoke(f,0,100,100) == Effect::Slow);
    CHECK(m.timeScale() < .4f);
    CHECK(m.invoke(f,0,100,100) == Effect::Pierce);
    CHECK(m.invoke(f,0,100,100) == Effect::None);
    m = {}; f.selected = 1;
    CHECK(m.invoke(f,0,10,100) == Effect::Shield);
    CHECK(m.absorb(200,10) == 0);
    CHECK(m.absorb(200,10) == 9);
    CHECK(m.absorb(200,1) == 200);
    m = {}; f.selected = 2;
    CHECK(m.invoke(f,3,10,100) == Effect::Mark);
    m.killed(3,4);
    CHECK(m.breaksShield(4));
    CHECK(m.invoke(f,4,10,100) == Effect::Volley);
}

TEST_CASE("Oath repeat selection rejects locked stages, carries pending rewards and respects configured gates")
{
    auto p = installed(3);
    EconomyModel wallet;
    const auto levels = campaign();
    CampaignProgressionState state;
    CHECK_FALSE(p.start(Order::Repeat, levels, 1, state, 100, 2));
    REQUIRE(p.start(Order::Repeat, levels, 1, state, 100, 1));
    CHECK_FALSE(p.act(Action::Promote,0,wallet));
    state.cleared.insert("one");
    Outcome out;
    out.nextMs = 500;
    out.gross = 100;
    SettlementSummary result{true,true,true};
    p.settle(wallet,result,1,out,levels,2,state);
    CHECK(p.report.stop == Stop::Reward);
    CHECK(wallet.totalCoins() == 100);
    state.rewarded.insert("one");
    REQUIRE(p.start(Order::Repeat,levels,2,state,100,1));
    result.stageAdvanced = false;
    for (int n=0; n<5; ++n) p.settle(wallet,result,1,out,levels,2,state);
    CHECK(p.trip.level == "one");
    CHECK(wallet.totalCoins() == 600);
    CHECK(p.trip.transit == 0);
    p.stop(Stop::Manual,wallet);
    state.cleared.insert("two");
    CHECK_FALSE(p.start(Order::Advance,levels,3,state,100));
    state.personalBossWins.insert("boss");
    CHECK_FALSE(p.start(Order::Advance,levels,3,state,100));
    p.rules.autonomy = false;
    CHECK_FALSE(p.start(Order::Advance,levels,3,state,100));
    CHECK_FALSE(p.start(Order::Repeat,levels,3,state,100,1));
    CHECK(p.act(Action::Auto,0,wallet));
}

TEST_CASE("Oath empty and malformed save extensions cannot unlock capabilities")
{
    auto p = installed(6);
    p.restore("");
    CHECK(p.machine.tier == 0);
    p.restore(R"({"v":1,"player":55,"tier":1,"levels":[65,5,5,5,5,5,5,5,5,5,5],"damage":[101,40],"selected":29,"tree":[15],"order":2,"start":20,"level":"!"})");
    CHECK(p.machine.levels[Ring] == 1);
    CHECK(p.machine.levels[Core] == 0);
    CHECK(p.machine.damage[Ring] == 0);
    CHECK(p.machine.damage[Motor] == 40);
    CHECK(p.faith.tree[0] == 0);
    CHECK_FALSE(p.trip.active());
}

TEST_CASE("Oath takeover requires a real alarm for rescue and cancels scheduled commands")
{
    auto p = installed(4);
    Battle b;
    b.engage(1);
    b.coordinate(.1f,p.machine,3);
    CHECK(b.commanded == 3);
    b.coordinate(.001f,p.machine,4);
    CHECK(b.commanded == 3);
    b.takeOver(true);
    CHECK_FALSE(b.result.rescued);
    CHECK(b.commanded == 0);
    b.engage(1);
    b.alarm = true;
    b.result.stats.machine.shots = 26;
    REQUIRE(b.takeOver(true));
    CHECK(b.result.stats.machine.shots == 26);
    CHECK(b.result.control(true) == Control::Rescue);
    CHECK(b.result.rescued);
    CHECK_FALSE(b.takeOver(true));
}

TEST_CASE("Oath warehouse raids are bounded, spare protected coins and damaged parts replay consistently")
{
    const auto levels = campaign();
    CampaignProgressionState state;
    int raids = 0;
    for (int id=1; id<=80; ++id)
    {
        auto p = installed(5);
        p.player = id;
        REQUIRE(p.start(Order::Advance,levels,1,state,100));
        p.beginReturn(1000);
        EconomyModel bank(3000);
        Outcome out;
        out.gross = 100;
        SettlementSummary loss{true,false,false};
        p.settle(bank,loss,1,out,levels,1,state);
        if (p.report.raided) ++raids;
        CHECK(p.report.raided <= p.rules.raidCap);
        CHECK(bank.totalCoins() == 3000 + p.report.gathered - p.report.lost - p.report.raided);
        Progress loaded;
        loaded.restore(p.encode());
        loaded.stop(Stop::Breach,bank);
        CHECK(loaded.machine.damage == p.machine.damage);
        CHECK(loaded.report.raided == p.report.raided);
        CHECK_FALSE(loaded.trip.active());
    }
    CHECK(raids > 0);
    CHECK(raids < 80);
}

TEST_CASE("Oath purchases use the configured currency, price step and path discount")
{
    auto p=installed(1);
    EconomyModel wallet(90,8);
    auto& rates=p.rules.costs;
    rates.improve[Ring]={Token::Crystals,{8,11},3};
    CHECK(p.price(Action::Improve,Ring)==8);
    CHECK(p.act(Action::Improve,Ring,wallet));
    CHECK(wallet.totalCoins()==90);
    CHECK(wallet.totalCrystals()==0);
    CHECK_FALSE(p.act(Action::Improve,Ring,wallet));
    CHECK(p.machine.levels[Ring]==2);
    wallet.grantCrystals(11);
    CHECK(p.act(Action::Improve,Ring,wallet));
    CHECK(p.price(Action::Improve,Ring)==14);
    p.rules.world=World::Branch;
    p.faith.path=Path::Mechanical;
    rates.mechanicalPercent=50;
    CHECK(p.price(Action::Improve,Ring)==7);
    rates.promote={Token::Faith,{0,7,10,12,20,25},0};
    p.faith.points=3;
    CHECK(p.act(Action::Promote,0,wallet));
    CHECK(p.faith.points==0);
    CHECK_FALSE(p.act(Action::Promote,0,wallet));
    CHECK(wallet.totalCoins()==90);
    rates.repair={Token::Crystals,{1,2,3,4,5,6,7,8},0};
    p.machine.damage[Ring]=40;
    CHECK(p.price(Action::Repair,Ring)==4);
    CHECK(p.price(Action::Repair,Winch)==-1);
    CHECK_FALSE(p.act(Action::Repair,Ring,wallet));
    CHECK(p.machine.efficiency(Winch)==80);
    wallet.grantCrystals(4);
    CHECK(p.act(Action::Repair,Ring,wallet));
    CHECK(p.machine.efficiency(Winch)==100);
    CHECK(wallet.totalCrystals()==0);
}

TEST_CASE("Oath offerings and study may spend different resources, without bypassing prerequisites")
{
    auto p=installed(1);
    EconomyModel wallet(72,4);
    p.rules.world=World::Branch;
    p.faith.path=Path::Divine;
    p.rules.costs.offer={Token::Crystals,{6,6,6,6},0};
    p.rules.costs.offerReduction=2;
    p.rules.costs.learn[0]={Token::Coins,{9,9,10,12},0};
    p.rules.costs.learnReduction=3;
    p.rules.costs.prayerGain=9;
    p.faith.prayers=1;
    REQUIRE(p.act(Action::Pray,0,wallet));
    CHECK(p.faith.points==9);
    CHECK_FALSE(p.act(Action::Learn,0,wallet));
    CHECK(wallet.totalCoins()==72);
    REQUIRE(p.act(Action::Offer,0,wallet));
    CHECK(wallet.totalCrystals()==0);
    CHECK_FALSE(p.act(Action::Offer,0,wallet));
    CHECK_FALSE(p.act(Action::Learn,3,wallet));
    REQUIRE(p.act(Action::Learn,0,wallet));
    CHECK_FALSE(p.act(Action::Learn,0,wallet));
    CHECK(wallet.totalCoins()==66);
    CHECK(p.faith.points==9);
}

TEST_CASE("The planner currency table loads as a whole and malformed rows do not overwrite it")
{
    auto text=ax::FileUtils::getInstance()->getStringFromFile("config/oath.json");
    REQUIRE_FALSE(text.empty());
    Rollout rollout;
    REQUIRE(rollout.parse(text));
    auto p=installed(1);
    p.rules=rollout.resolve(123);
    auto before=p.quote(Action::Improve,Ring);
    const auto key=text.find("\"currency\"");
    REQUIRE(key!=std::string::npos);
    text.replace(key,10,"\"invalid\"");
    CHECK_FALSE(rollout.parse(text));
    p.rules=rollout.resolve(123);
    CHECK(p.quote(Action::Improve,Ring).currency==before.currency);
    CHECK(p.quote(Action::Improve,Ring).amount==before.amount);
}

TEST_CASE("The bow holds a nocked arrow at full draw until a shot starts a new reload")
{
    for (const auto pose : {BowPose::sample(0, 0), BowPose::sample(0, 1), BowPose::sample(-.01f, 1)})
    {
        CHECK(pose.draw == 1);
        CHECK(pose.arrow == 1);
        CHECK(pose.progress == 1);
        CHECK(pose.rebound == 0);
        CHECK(BowPose::reach - pose.draw * BowPose::pullDistance == doctest::Approx(BowPose::releaseReach));
    }

    const auto fired = BowPose::sample(1, 1);
    CHECK(fired.draw == 1);
    CHECK(fired.arrow == 0);
    CHECK(fired.progress == 0);
    CHECK(BowPose::sample(.95f, 1).draw < fired.draw);
}

TEST_CASE("The bowstring never springs forward after nocking, including the final reload tick")
{
    for (float duration : {.05f, .18f, .8f, 1.f})
    {
        CAPTURE(duration);
        auto previous = BowPose::sample(duration, duration);
        CHECK(previous.arrow == 0);
        CHECK(BowPose::sample(duration * .6f, duration).draw < .2f);
        const auto drawn = BowPose::sample(duration * .1f, duration);
        CHECK(drawn.arrow == 1);
        CHECK(drawn.draw == doctest::Approx(1.f));
        CHECK(drawn.progress < 1);
        for (int i = 1; i <= 100; ++i)
        {
            const auto pose = BowPose::sample(duration * (100 - i) / 100, duration);
            CHECK(pose.draw >= 0);
            CHECK(pose.draw <= 1);
            CHECK(pose.progress == doctest::Approx(.01 * i).epsilon(.00001));
            CHECK(pose.arrow >= previous.arrow);
            if (previous.arrow > 0) CHECK(pose.draw >= previous.draw);
            previous = pose;
        }
        CHECK(previous.draw == 1);
        CHECK(previous.arrow == 1);
    }
}

TEST_CASE("Only the empty string overshoots, once per release and before the next arrow")
{
    for (float duration : {.05f, .2f, 1.f, 2.f})
    {
        CAPTURE(duration);
        const auto peak = BowPose::sample(.932f * duration, duration);
        CHECK(peak.rebound == doctest::Approx(1.f));
        CHECK(peak.draw == 0);
        CHECK(peak.arrow == 0);
        int impulses = 0;
        float previous = 0;
        for (int tick = 0; tick <= 200; ++tick)
        {
            const auto pose = BowPose::sample(duration * (1 - tick / 200.f), duration);
            CHECK(pose.rebound >= 0);
            CHECK(pose.rebound <= 1);
            if (pose.rebound > 0)
            {
                if (previous == 0) ++impulses;
                CHECK(pose.progress <= .136f);
                CHECK(pose.draw == 0);
                CHECK(pose.arrow == 0);
            }
            previous = pose.rebound;
        }
        CHECK(impulses == 1);
    }
}

TEST_CASE("The light on the nock travels with the back of a constant-length arrow")
{
    for (int tick = 54; tick <= 100; ++tick)
    {
        const auto pose = BowPose::sample((100 - tick) / 100.f, 1.f);
        const float head = BowPose::releaseReach + BowPose::pullDistance * (1 - pose.draw);
        CHECK(head + pose.nockDepth() == doctest::Approx(95 * .64f * 1.075f));
        CHECK(pose.nockDepth() > pose.tipDepth());
    }
}

TEST_CASE("Release, vibration, nocking and draw all scale with the actual shot interval")
{
    // 同一阶段在敏捷、疾射增益、自动机绞盘和战损影响下都应呈现相同姿态。
    for (float duration : {.05f, .16f, .18f, .2f, .5f, .8f, 1.36f, 2.f})
    {
        CAPTURE(duration);
        for (float elapsed : {.03f, .07f, .12f, .25f, .55f, .67f, .81f, .95f})
        {
            CAPTURE(elapsed);
            const float left = 1 - elapsed;
            const auto normal = BowPose::sample(left, 1.f);
            const auto pose = BowPose::sample(duration * left, duration);
            CHECK(pose.draw == doctest::Approx(normal.draw).epsilon(.00001));
            CHECK(pose.arrow == doctest::Approx(normal.arrow).epsilon(.00001));
            CHECK(pose.rebound == doctest::Approx(normal.rebound).epsilon(.00001));
            CHECK(pose.progress == doctest::Approx(elapsed).epsilon(.00001));
        }
    }
}

TEST_CASE("Oath retry and next preserve the operator but never bypass attendance or restart a trip")
{
    auto p = installed(2);
    p.orders.autoBow = false;
    Battle b;
    b.begin(p, false, 0);
    CHECK_FALSE(b.automatic);
    b.engage(.5f);
    b.recordShot(7);
    b.begin(p, true, .5f);
    CHECK(b.automatic);
    CHECK(b.result.stats.machine.shots == 0);
    CHECK(b.result.stats.player.shots == 0);
    CHECK_FALSE(p.trip.active());
    p.orders.autoBow = true;
    REQUIRE(b.takeOver(false));
    b.begin(p, true, 0);
    CHECK_FALSE(b.automatic);
    b.engage(0);
    b.begin(p, true, 0);
    CHECK(b.automatic);
    p.orders.autoBow = false;
    b.begin(p, false, 0);
    CHECK_FALSE(b.automatic);
}

TEST_CASE("Identical bosses can require different attendance regardless of earlier victories")
{
    auto levels = campaign();
    levels[1].waves = levels[2].waves;
    auto p = installed(1);
    CampaignProgressionModel model({"one","two","three"});
    REQUIRE(model.completeStage(1, false));
    REQUIRE(p.start(Order::Advance,levels,2,model.state(),100));
    levels[1].presence = Attendance::Boss;
    CHECK(p.checkTrip(levels,2,model.state()).reason == Stop::Boss);
    EconomyModel bank;
    p.reconcileTrip(bank,levels,model,200);
    CHECK(p.report.requestsSummons(2, Attendance::Boss));
    p.orders.autoBow = true;
    Battle first;
    first.begin(p,false,0);
    REQUIRE(first.automatic);
    first.recordShot();
    CHECK(first.result.stats.player.shots == 0);
    CHECK(first.result.stats.machine.shots == 1);
    REQUIRE(model.completeStage(2, false));
    CHECK_FALSE(p.start(Order::Advance,levels,3,model.state(),200));
    CHECK_FALSE(p.start(Order::Repeat,levels,3,model.state(),200,2));
    levels[2].presence = Attendance::Free;
    CHECK(p.start(Order::Advance,levels,3,model.state(),200));
}

TEST_CASE("Oath story and tutorial gates stop old orders and repeats but allow automatic shooting")
{
    const auto base = campaign();
    for (const auto reason : {Attendance::Story, Attendance::Tutorial})
    {
        auto levels = base;
        levels[1].presence = reason;
        auto p = installed(1);
        CampaignProgressionState state;
        state.personalBossWins.insert("boss");
        REQUIRE(p.start(Order::Advance,levels,1,state,100));
        EconomyModel bank;
        state.cleared.insert("one"); state.rewarded.insert("one");
        Outcome out; out.nextMs=200; out.gross=100;
        SettlementSummary win{true,true,true};
        p.settle(bank,win,1,out,levels,2,state);
        CHECK_FALSE(p.trip.active());
        CHECK(p.report.stop==(reason==Attendance::Story ? Stop::Story : Stop::Tutorial));
        CHECK(p.report.stage == 2);
        CHECK(p.report.wave == 0);
        CHECK(p.report.requestsSummons(2, reason) == (reason == Attendance::Story));
        CHECK(bank.totalCoins()==100);
        CHECK_FALSE(p.start(Order::Advance,levels,2,state,200));
        state.cleared.insert("two");
        CHECK_FALSE(p.start(Order::Repeat,levels,3,state,200,2));
        REQUIRE(p.start(Order::Repeat,levels,3,state,200));
        CHECK(p.trip.level=="one");
        p.trip.level="two";
        CHECK(p.checkTrip(levels,3,state).reason!=Stop::None);
        Battle b;
        p.stop(Stop::Manual,bank);
        b.begin(p,false,0);
        b.engage(0);
        CHECK(b.automatic);
    }
}

TEST_CASE("A restored repeat names the blocked level even if the next campaign level has the same gate")
{
    auto levels = campaign();
    CampaignProgressionModel campaignState({"one", "two", "three"});
    campaignState.setHighestClearedStage(2);
    campaignState.setHighestRewardedStage(2);
    auto old = installed(1);
    REQUIRE(old.start(Order::Repeat, levels, 3, campaignState.state(), 100, 1));
    old.trip.transit = 7;
    // 旧关移动到另一位置且现在需要亲征。重守和推进都须按稳定 ID 找目标。
    std::swap(levels[0], levels[1]);
    levels[1].presence = Attendance::Boss;
    CampaignProgressionModel reordered({"two", "one", "three"}, campaignState.state());
    Progress loaded;
    loaded.restore(old.encode());
    loaded.rules = old.rules;
    EconomyModel wallet(500);
    loaded.reconcileTrip(wallet, levels, reordered, 200);
    CHECK_FALSE(loaded.trip.active());
    CHECK(loaded.report.stage == 2);
    CHECK(loaded.report.wave == 0);
    CHECK(loaded.report.stop == Stop::Boss);
    CHECK_FALSE(loaded.report.requestsSummons(reordered.nextStage(), Attendance::Boss));
    REQUIRE(loaded.journal.pending());
    CHECK(loaded.journal.entries().front().stage == 2);
    CHECK(loaded.journal.entries().front().delivered == 7);
    CHECK(wallet.totalCoins() == 507);
    Progress again;
    again.restore(loaded.encode());
    again.reconcileTrip(wallet, levels, reordered, 300);
    CHECK(again.encode() == loaded.encode());
    CHECK(wallet.totalCoins() == 507);
}

TEST_CASE("Pending legacy gate corrects the previous stage once, without changing battle history or money")
{
    const auto levels = campaign();
    CampaignProgressionModel model({"one", "two", "three"});
    model.setHighestClearedStage(2);
    model.setHighestRewardedStage(2);
    auto old = installed(1);
    old.report.stop = Stop::Boss;
    old.report.stage = 2;
    old.report.wave = 4;
    old.history.record({"two", 2, 4, 89, true, Control::Automatic, 1, Policy::Wall, Order::Advance});
    old.journal.begin(100);
    old.journal.record({0, Stop::Boss, 2, 1, 17, 0, 0, 3});
    old.journal.finish();
    EconomyModel wallet(517);
    Progress loaded;
    loaded.restore(old.encode());
    loaded.reconcileTrip(wallet, levels, model, 200);
    REQUIRE(loaded.journal.pending());
    CHECK(loaded.report.requestsSummons(3, Attendance::Boss));
    CHECK(loaded.report.wave == 0);
    CHECK(loaded.journal.entries().front().stage == 3);
    CHECK(loaded.journal.entries().front().delivered == 17);
    CHECK(loaded.journal.entries().front().returnedAt == 100);
    REQUIRE(loaded.history.entries().size() == 1);
    CHECK(loaded.history.entries().front().stage == 2);
    CHECK(loaded.history.entries().front().wave == 4);
    const auto corrected = loaded.encode();
    loaded.reconcileTrip(wallet, levels, model, 300);
    CHECK(loaded.encode() == corrected);
    // 未读记录不符或主线已跨过多关时，不能把新的首领当成旧求援的目标。
    loaded.restore(old.encode());
    loaded.journal.restore({{100, Stop::Story, 2}}, true);
    const auto unrelated = loaded.encode();
    loaded.reconcileTrip(wallet, levels, model, 300);
    CHECK(loaded.encode() == unrelated);
    loaded.restore(old.encode());
    loaded.report.stage = 1;
    loaded.history.record({"one", 1, 4, 89, true, Control::Automatic, 1, Policy::Wall, Order::Advance});
    loaded.journal.restore({{100, Stop::Boss, 1}}, true);
    const auto skipped = loaded.encode();
    loaded.reconcileTrip(wallet, levels, model, 300);
    CHECK(loaded.encode() == skipped);
    old.journal.acknowledge();
    old.reconcileTrip(wallet, levels, model, 400);
    CHECK(old.journal.entries().front().stage == 2);
    CHECK(wallet.totalCoins() == 517);
}

TEST_CASE("Offline receipts accumulate only settled deltas and survive reload without replaying rewards")
{
    auto p=installed(1);
    auto& journal=p.journal;
    OfflineReceipt r{0,Stop::None,23,1,0,0,41,7,0,3,19,5};
    journal.record(r);
    CHECK(journal.entries().empty());
    journal.begin(2000);
    journal.record(r);
    Progress resumed;
    resumed.restore(p.encode());
    REQUIRE(resumed.journal.pending());
    CHECK_FALSE(resumed.journal.catchingUp());
    resumed.journal.begin(2100);
    resumed.journal.record({0,Stop::Boss,24,1,58,0,0,3,0,2,17,5});
    resumed.journal.finish();
    REQUIRE(resumed.journal.entries().size()==1);
    const auto latest=resumed.journal.entries().front();
    CHECK(latest.delivered==58);
    CHECK(latest.transit==0);
    CHECK(latest.wins==2);
    CHECK(latest.costs==10);
    CHECK(latest.faith==10);
    CHECK(latest.crystals==5);
    CHECK(latest.experience==36);
    CHECK(latest.stop==Stop::Boss);
    resumed.journal.acknowledge();
    resumed.restore(resumed.encode());
    CHECK_FALSE(resumed.journal.pending());
    CHECK(resumed.journal.entries().size()==1);
    for (int i=1; i<=12; ++i)
    {
        resumed.journal.begin(3000+i);
        resumed.journal.record({0,Stop::Breach,i,0,10,20,0,5,8});
        resumed.journal.finish();
        resumed.journal.acknowledge();
    }
    resumed.restore(resumed.encode());
    REQUIRE(resumed.journal.entries().size()==OfflineJournal::capacity);
    CHECK(resumed.journal.entries().front().stage==12);
    CHECK(resumed.journal.entries().back().stage==3);
    CHECK(resumed.journal.entries().front().raided==20);
    resumed.restore(R"({"v":1,"player":1,"unread":1,"returns":[null,{},{"at":300,"stage":3,"stop":9999}]})");
    CHECK_FALSE(resumed.journal.pending());
    CHECK(resumed.journal.entries().empty());
}

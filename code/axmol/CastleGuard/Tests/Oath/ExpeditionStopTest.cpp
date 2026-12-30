#include "Oath/OathProgress.h"
#include "doctest/doctest.h"

#include <limits>

using namespace oath;

namespace
{
struct TripFixture
{
    std::vector<LevelConfig> levels{3};
    CampaignProgressionModel campaign{{"one", "two", "three"}};
    Progress guard;

    TripFixture()
    {
        levels[0].id = "one";
        levels[1].id = "two";
        levels[2].id = "three";
        guard.player = 781;
        guard.machine.promote();
        guard.rules.autonomy = true;
    }
};
}

TEST_SUITE("Expedition stop")
{
    TEST_CASE("vigil and recall during regroup name the destination and keep the last battle intact")
    {
        TripFixture f;
        auto& p = f.guard;
        EconomyModel bank(500);
        p.rules.offlineMinutes = 1;
        REQUIRE(p.start(Order::Advance, f.levels, 1, f.campaign.state(), 100));
        p.beginReturn(60100);
        REQUIRE(f.campaign.completeStage(1, false));
        Outcome result;
        result.wave = 4;
        result.gross = 20;
        result.nextMs = 40100;
        SettlementSummary win{true, true, true};
        p.settle(bank, win, 1, result, f.levels, 2, f.campaign.state());
        REQUIRE(p.trip.level == "two");
        REQUIRE(p.trip.transit == 17);
        const int stage = p.checkTrip(f.levels, 2, f.campaign.state()).stage;
        REQUIRE(stage == 2);
        SUBCASE("offline limit")
        {
            p.journal.record({0, Stop::None, 1, 1, 0, 0, 17, 3});
            p.finishReturn(bank, stage);
            CHECK(p.report.stop == Stop::Vigil);
            REQUIRE(p.journal.entries().size() == 1);
            const auto& receipt = p.journal.entries().front();
            CHECK(receipt.stage == stage);
            CHECK(receipt.delivered == 17);
            CHECK(receipt.transit == 0);
            CHECK(receipt.wins == 1);
            CHECK(receipt.costs == 3);
        }
        SUBCASE("manual recall")
        {
            p.journal.finish();
            CHECK(p.stop(Stop::Manual, bank, stage) == 17);
            CHECK(p.report.stop == Stop::Manual);
            CHECK_FALSE(p.journal.pending());
        }
        CHECK_FALSE(p.trip.active());
        CHECK(p.report.stage == stage);
        CHECK(p.report.wave == 0);
        CHECK(p.report.delivered == 17);
        REQUIRE(p.history.entries().size() == 1);
        CHECK(p.history.entries().front().stage == 1);
        CHECK(p.history.entries().front().wave == 4);
        CHECK(p.stop(Stop::Manual, bank, 3) == 0);
        CHECK(p.report.stage == stage);
        CHECK(bank.totalCoins() == 517);
    }

    TEST_CASE("a stopped old order updates the unread receipt even when nothing fits in the wallet")
    {
        TripFixture f;
        f.campaign.setHighestClearedStage(2);
        f.campaign.setHighestRewardedStage(2);
        auto& p = f.guard;
        REQUIRE(p.start(Order::Repeat, f.levels, 3, f.campaign.state(), 100, 1));
        Stop reason = Stop::Disabled;
        int stoppedStage = 1;
        int transit = 7;
        SUBCASE("disabled repeat, full wallet") { p.rules.autonomy = false; }
        SUBCASE("the interrupted takeover already brought the convoy home")
        {
            p.trip.startMs = 0;
            transit = 0;
            reason = Stop::Takeover;
        }
        SUBCASE("removed level falls back to the current campaign position")
        {
            p.trip.level = "deleted";
            stoppedStage = 3;
            reason = Stop::Changed;
        }
        p.trip.transit = transit;
        p.report.delivered = 31;
        p.journal.begin(200);
        p.journal.record({0, Stop::None, 1, 5, 31, 0, transit, 9});
        p.journal.finish();
        Progress restored;
        restored.restore(p.encode());
        restored.rules = p.rules;
        EconomyModel wallet(std::numeric_limits<int>::max());
        restored.reconcileTrip(wallet, f.levels, f.campaign, 300);
        CHECK_FALSE(restored.trip.active());
        CHECK(restored.report.stage == stoppedStage);
        CHECK(restored.report.wave == 0);
        CHECK(restored.report.stop == reason);
        CHECK(restored.report.delivered == 31);
        REQUIRE(restored.journal.pending());
        REQUIRE(restored.journal.entries().size() == 1);
        const auto& receipt = restored.journal.entries().front();
        CHECK(receipt.stage == stoppedStage);
        CHECK(receipt.stop == reason);
        CHECK(receipt.wins == 5);
        CHECK(receipt.transit == 0);
        CHECK(receipt.delivered == 31);
        CHECK(receipt.costs == 9);
        const auto saved = restored.encode();
        restored.restore(saved);
        restored.reconcileTrip(wallet, f.levels, f.campaign, 400);
        CHECK(restored.encode() == saved);
        CHECK(wallet.totalCoins() == std::numeric_limits<int>::max());
    }

    TEST_CASE("only an unread matching vigil receipt can repair the legacy stop position")
    {
        TripFixture f;
        auto& p = f.guard;
        p.report.stage = 1;
        p.report.wave = 4;
        p.report.stop = Stop::Vigil;
        p.journal.restore({{200, Stop::Vigil, 2, 1, 17}}, true);
        EconomyModel wallet(517);
        SUBCASE("same return")
        {
            p.reconcileTrip(wallet, f.levels, f.campaign, 300);
            CHECK(p.report.stage == 2);
            CHECK(p.report.wave == 0);
        }
        SUBCASE("acknowledged return")
        {
            p.journal.acknowledge();
            p.reconcileTrip(wallet, f.levels, f.campaign, 300);
            CHECK(p.report.stage == 1);
            CHECK(p.report.wave == 4);
        }
        SUBCASE("different stop")
        {
            p.report.stop = Stop::Breach;
            p.reconcileTrip(wallet, f.levels, f.campaign, 300);
            CHECK(p.report.stage == 1);
            CHECK(p.report.wave == 4);
        }
        CHECK(p.journal.entries().front().returnedAt == 200);
        CHECK(wallet.totalCoins() == 517);
    }
}

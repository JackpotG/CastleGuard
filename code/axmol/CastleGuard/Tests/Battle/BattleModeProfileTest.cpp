#include "Battle/BattleModeProfile.h"
#include "doctest/doctest.h"

#include <string>

TEST_SUITE("BattleModeProfile")
{
    TEST_CASE("every mode has its own profile and the profile points back at its mode")
    {
        for (const auto mode : {GameMode::Core, GameMode::Campaign, GameMode::Endless})
        {
            const auto& profile = profileFor(mode);
            INFO(profile.id);
            CHECK(profile.mode == mode);
            CHECK(std::string(profile.id).size() > 0);
            CHECK(std::string(profile.displayName).size() > 0);
            CHECK(std::string(profile.homeName).size() > 0);
        }
        CHECK(&profileFor(GameMode::Core) != &profileFor(GameMode::Campaign));
        CHECK(&profileFor(GameMode::Campaign) != &profileFor(GameMode::Endless));
    }

    TEST_CASE("campaign is the baseline: stage scaling, supplies, research tree and rewards")
    {
        const auto& campaign = profileFor(GameMode::Campaign);
        CHECK(campaign.scalesEnemyHealthWithStage);
        CHECK(campaign.consumesCampaignSupplies);
        CHECK(campaign.usesResearchTree);
        CHECK(campaign.offersCampaignRewards);
        CHECK_FALSE(campaign.appliesRunBuffs);
        CHECK(campaign.fireRate == FireRateSource::Campaign);
        CHECK(campaign.home == HomeKind::CampaignCity);
        CHECK(campaign.plaque == nullptr);  // 城门铭牌显示当前关数
    }

    TEST_CASE("core keeps the stable baseline: no research tree, no stage scaling, baseline skills open")
    {
        const auto& core = profileFor(GameMode::Core);
        CHECK(core.waveSource == WaveSource::CoreBaseline);
        CHECK(core.settlement == SettlementKind::Practice);
        CHECK_FALSE(core.usesResearchTree);
        CHECK(core.opensBaselineSkills);
        CHECK_FALSE(core.scalesEnemyHealthWithStage);
        CHECK_FALSE(core.consumesCampaignSupplies);
        CHECK(core.fireRate == FireRateSource::Fast);
    }

    TEST_CASE("endless differs only in waves, run buffs and settlement")
    {
        const auto& endless = profileFor(GameMode::Endless);
        CHECK(endless.waveSource == WaveSource::EndlessGenerated);
        CHECK(endless.clearOutcome == WaveClearOutcome::EndlessAdvance);
        CHECK(endless.settlement == SettlementKind::Endless);
        CHECK(endless.appliesRunBuffs);
        CHECK(endless.usesResearchTree);
        CHECK_FALSE(endless.opensBaselineSkills);
        CHECK_FALSE(endless.consumesCampaignSupplies);
    }

    TEST_CASE("only the endless mode advances after a cleared wave; the others settle as victory")
    {
        CHECK(profileFor(GameMode::Core).clearOutcome == WaveClearOutcome::Victory);
        CHECK(profileFor(GameMode::Campaign).clearOutcome == WaveClearOutcome::Victory);
        CHECK(profileFor(GameMode::Endless).clearOutcome == WaveClearOutcome::EndlessAdvance);
    }

    TEST_CASE("the three modes cover three different homes, wave sources and settlements")
    {
        const GameMode modes[] = {GameMode::Core, GameMode::Campaign, GameMode::Endless};
        for (size_t a = 0; a < 3; ++a)
            for (size_t b = a + 1; b < 3; ++b)
            {
                const auto& x = profileFor(modes[a]);
                const auto& y = profileFor(modes[b]);
                CHECK(x.home != y.home);
                CHECK(x.waveSource != y.waveSource);
                CHECK(x.settlement != y.settlement);
            }
    }
}

#include "Battle/BattleModeProfile.h"

namespace
{
const BattleModeProfile CORE{
    GameMode::Core, "core", "玩法核心", "DevelopmentMenu][Core", "开发入口", "核心",
    WaveSource::CoreBaseline, WaveClearOutcome::Victory, SettlementKind::Practice, HomeKind::EntryMenu,
    FireRateSource::Fast,
    /*scalesEnemyHealthWithStage*/ false, /*consumesCampaignSupplies*/ false, /*appliesRunBuffs*/ false,
    /*usesResearchTree*/ false, /*opensBaselineSkills*/ true, /*offersCampaignRewards*/ false};

const BattleModeProfile CAMPAIGN{
    GameMode::Campaign, "campaign", "闯关模式", "Campaign", "王城", nullptr,
    WaveSource::CampaignLevel, WaveClearOutcome::Victory, SettlementKind::Campaign, HomeKind::CampaignCity,
    FireRateSource::Campaign,
    /*scalesEnemyHealthWithStage*/ true, /*consumesCampaignSupplies*/ true, /*appliesRunBuffs*/ false,
    /*usesResearchTree*/ true, /*opensBaselineSkills*/ false, /*offersCampaignRewards*/ true};

const BattleModeProfile ENDLESS{
    GameMode::Endless, "endless", "肉鸽模式", "GameModes][Endless", "无尽主页", "无尽",
    WaveSource::EndlessGenerated, WaveClearOutcome::EndlessAdvance, SettlementKind::Endless, HomeKind::EndlessHome,
    FireRateSource::Fast,
    /*scalesEnemyHealthWithStage*/ false, /*consumesCampaignSupplies*/ false, /*appliesRunBuffs*/ true,
    /*usesResearchTree*/ true, /*opensBaselineSkills*/ false, /*offersCampaignRewards*/ false};
}  // namespace

const BattleModeProfile& profileFor(GameMode mode)
{
    switch (mode)
    {
    case GameMode::Core: return CORE;
    case GameMode::Endless: return ENDLESS;
    case GameMode::Campaign: break;
    }
    return CAMPAIGN;
}

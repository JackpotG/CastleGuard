#include "Campaign/CampaignCatalog.h"

#include "axmol.h"

using namespace ax;

#ifndef CG_DEBUG_TOOLS
#define CG_DEBUG_TOOLS 1
#endif

const CampaignCatalog& CampaignCatalog::shared()
{
    static const CampaignCatalog catalog = [] {
        CampaignCatalog result;
        result.load();
        return result;
    }();
    return catalog;
}

bool CampaignCatalog::load()
{
    const std::string text = FileUtils::getInstance()->getStringFromFile("config/waves.json");
    std::string error;
    const bool loaded = _campaign.loadFromJson(text, &error);
    if (!loaded)
    {
        _campaign.useFallback();
        AXLOGW("[Campaign] config invalid, using fallback: {}", error);
    }

    if (!_endless.loadFromJson(FileUtils::getInstance()->getStringFromFile("config/endless-waves.json"), &error))
    {
        _endless.useFallback();
        AXLOGW("[Wave][GameModes][Endless] invalid template, using fallback: {}", error);
    }

    for (size_t i = 0; i < _campaign.levels().size(); ++i)
    {
        const auto& level = _campaign.levels()[i];
        AXLOGI("[Campaign] level configured: stage={}, id={}, chapter={}, waves={}, enemies={}, crystals={}", i + 1,
               level.id, level.chapterId, level.waves.size(), level.configuredEnemyCount(), level.clearCrystals);
    }

#if CG_DEBUG_TOOLS
    const std::string coreText = FileUtils::getInstance()->getStringFromFile("config/core-waves.json");
    std::string coreError;
    const bool coreLoaded = _coreBattle.loadFromJson(coreText, &coreError);
    if (!coreLoaded)
    {
        _coreBattle = _campaign;
        AXLOGW("[Campaign][DevelopmentMenu][Core] baseline config invalid, using campaign fallback: {}",
               coreError);
    }
    else
    {
        const auto& core = _coreBattle.levels().front();
        AXLOGI("[Campaign][DevelopmentMenu][Core] baseline configured: waves={}, enemies={}",
               core.waves.size(), core.configuredEnemyCount());
    }
    return loaded && coreLoaded;
#else
    return loaded;
#endif
}

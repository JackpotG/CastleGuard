#pragma once

#include "Campaign/CampaignConfig.h"

class CampaignCatalog
{
public:
    static const CampaignCatalog& shared();
    bool load();
    const CampaignConfig& campaign() const { return _campaign; }
    const CampaignConfig& coreBattle() const { return _coreBattle; }

private:
    CampaignConfig _campaign;
    CampaignConfig _coreBattle;
};

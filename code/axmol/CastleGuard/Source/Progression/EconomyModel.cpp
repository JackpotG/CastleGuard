#include "Progression/GameData.h"
#include "Progression/SaturatingInt.h"

#include <algorithm>

EconomyModel::EconomyModel(int totalCoins, int totalCrystals)
    : _totalCoins(std::max(0, totalCoins)), _totalCrystals(std::max(0, totalCrystals))
{}

void EconomyModel::startRun()
{
    _runKills        = 0;
    _runCoins        = 0;
    _checkpointKills = 0;
    _checkpointCoins = 0;
    _runActive       = true;
}

bool EconomyModel::recordKill(int coins)
{
    if (!_runActive)
    {
        return false;
    }
    _runKills = addClamped(_runKills, 1);
    _runCoins = addClamped(_runCoins, std::max(0, coins));
    return true;
}

void EconomyModel::checkpointRun()
{
    if (_runActive)
    {
        _checkpointKills = _runKills;
        _checkpointCoins = _runCoins;
    }
}

void EconomyModel::rewindToCheckpoint()
{
    if (_runActive)
    {
        _runKills = _checkpointKills;
        _runCoins = _checkpointCoins;
    }
}

SettlementSummary EconomyModel::settle(bool victory, int clearCrystalReward)
{
    SettlementSummary result;
    result.victory       = victory;
    result.totalCoins    = _totalCoins;
    result.totalCrystals = _totalCrystals;
    if (!_runActive)
    {
        return result;
    }

    result.committed       = true;
    result.kills           = _runKills;
    result.coinsEarned     = _runCoins;
    result.crystalsEarned  = victory ? std::max(0, clearCrystalReward) : 0;
    _totalCoins            = addClamped(_totalCoins, result.coinsEarned);
    _totalCrystals         = addClamped(_totalCrystals, result.crystalsEarned);
    result.totalCoins      = _totalCoins;
    result.totalCrystals   = _totalCrystals;
    _runActive             = false;
    return result;
}

SettlementSummary EconomyModel::discardRun(bool victory)
{
    SettlementSummary result;
    result.victory       = victory;
    result.totalCoins    = _totalCoins;
    result.totalCrystals = _totalCrystals;
    if (!_runActive)
    {
        return result;
    }

    result.committed = true;
    result.kills     = _runKills;
    _runKills        = 0;
    _runCoins        = 0;
    _checkpointKills = 0;
    _checkpointCoins = 0;
    _runActive       = false;
    return result;
}

bool EconomyModel::spendCoins(int amount)
{
    if (amount <= 0 || _totalCoins < amount)
    {
        return false;
    }
    _totalCoins -= amount;
    return true;
}

bool EconomyModel::spendCrystals(int amount)
{
    if (amount <= 0 || _totalCrystals < amount)
    {
        return false;
    }
    _totalCrystals -= amount;
    return true;
}

void EconomyModel::grantCoins(int amount)
{
    _totalCoins = addClamped(_totalCoins, std::max(0, amount));
}

void EconomyModel::grantCrystals(int amount)
{
    _totalCrystals = addClamped(_totalCrystals, std::max(0, amount));
}

#if CG_DEBUG_TOOLS
void EconomyModel::debugSetBalances(int coins, int crystals)
{
    _totalCoins    = std::max(0, coins);
    _totalCrystals = std::max(0, crystals);
}
#endif

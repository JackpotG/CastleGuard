#pragma once

#include "Campaign/CollectionModel.h"
#include "Campaign/StarRating.h"

#ifndef CG_DEBUG_TOOLS
#define CG_DEBUG_TOOLS 1
#endif

// 一局战斗结算出的不可变结果。UI 只读这份结果，不自行计算奖励。
struct SettlementSummary
{
    bool committed       = false;
    bool victory         = false;
    bool stageAdvanced   = false;
    int kills            = 0;
    int coinsEarned      = 0;
    int crystalsEarned   = 0;
    int totalCoins       = 0;
    int totalCrystals    = 0;
    CodexUpdate codex;  // 本局新遇见、新收录的怪物，及已计入钱包的首次收录奖励
    StarUpdate stars;   // 本局的通关评级，只有闯关胜利才适用
};

// 纯经济规则：不依赖引擎、不读写磁盘，便于单元测试和未来跨引擎复用。
class EconomyModel
{
public:
    static constexpr int COINS_PER_KILL       = 1;
    static constexpr int CLEAR_CRYSTAL_REWARD = 5;

    explicit EconomyModel(int totalCoins = 0, int totalCrystals = 0);

    void startRun();
    bool recordKill(int coins = COINS_PER_KILL);
    void checkpointRun();
    void rewindToCheckpoint();
    SettlementSummary settle(bool victory, int clearCrystalReward = CLEAR_CRYSTAL_REWARD);
    SettlementSummary discardRun(bool victory);
    bool spendCoins(int amount);
    bool spendCrystals(int amount);
    // 返回钱包实际增加的数量，达到余额上限时可能少于发放额。
    int grantCoins(int amount);
    int grantCrystals(int amount);
#if CG_DEBUG_TOOLS
    void debugSetBalances(int coins, int crystals);
#endif

    int totalCoins() const { return _totalCoins; }
    int totalCrystals() const { return _totalCrystals; }
    int runKills() const { return _runKills; }
    int runCoins() const { return _runCoins; }
    bool runActive() const { return _runActive; }

private:
    int _totalCoins      = 0;
    int _totalCrystals   = 0;
    int _runKills        = 0;
    int _runCoins        = 0;
    int _checkpointKills = 0;
    int _checkpointCoins = 0;
    bool _runActive      = false;
};

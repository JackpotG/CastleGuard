#pragma once

// 三种玩法（核心验证、闯关、无尽）共用同一套对战系统：同一座城墙、同一把弓、同一批怪物与技能、
// 同一个暂停与结算流程。它们之间所有的差别都收在这里：一份只读的“模式档案”，
// 由启动方式选定，战斗代码只查询档案，不再到处判断“现在是哪个模式”。
// 这是纯数据，不依赖 Axmol，可以直接单元测试。
enum class GameMode
{
    Core,
    Campaign,
    Endless,
};

// 本局从哪里取波次。
enum class WaveSource
{
    CoreBaseline,     // 核心验证：把基线关卡的全部波次连成一条
    CampaignLevel,    // 闯关：当前关卡自己的波次
    EndlessGenerated, // 无尽：逐波按规则生成
};

// 一波清完之后做什么。
enum class WaveClearOutcome
{
    Victory,       // 通关：进入胜利结算
    EndlessAdvance // 无尽：每三波给一次增益三选一，否则直接下一波
};

// 一局结束时怎样入账。
enum class SettlementKind
{
    Practice,
    Campaign,
    Endless,
};

// 战斗结束或中途退出后回到哪里。
enum class HomeKind
{
    EntryMenu,    // 开发入口菜单
    CampaignCity, // 主城（镜头从城墙向城内平移）
    EndlessHome,  // 无尽主页面板
};

// 弓的基础射击间隔取自哪一项调参。
enum class FireRateSource
{
    Campaign,
    Fast,
};

struct BattleModeProfile
{
    GameMode mode;
    const char* id;          // 日志用的短名
    const char* displayName; // 开发面板里显示的名字
    const char* logTag;      // 波次日志的分类标签
    const char* homeName;    // 战斗设置里“返回”按钮的去处名称
    const char* plaque;      // 城门铭牌上的字；nullptr 表示显示当前关数

    WaveSource waveSource;
    WaveClearOutcome clearOutcome;
    SettlementKind settlement;
    HomeKind home;
    FireRateSource fireRate;

    bool scalesEnemyHealthWithStage; // 怪物血量随关卡递增（否则按第 1 关）
    bool consumesCampaignSupplies;   // 开局消耗主城里备好的补给
    bool appliesRunBuffs;            // 本局增益三选一生效，并显示增益条
    bool usesResearchTree;           // 允许使用研究树战斗（核心基线固定不用）
    bool opensBaselineSkills;        // 稳定基线：不看存档解锁，直接开放基础技能
    bool offersCampaignRewards;      // 首通后弹出首通奖励三选一
};

const BattleModeProfile& profileFor(GameMode mode);

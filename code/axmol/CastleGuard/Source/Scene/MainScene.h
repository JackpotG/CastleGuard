/****************************************************************************
 Copyright (c) 2017-2018 Xiamen Yaji Software Co., Ltd.
 Copyright (c) 2019-present Axmol Engine contributors (see AUTHORS.md).

 https://axmol.dev/

 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in
 all copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 THE SOFTWARE.
 ****************************************************************************/

#pragma once

#include <optional>
#include "Audio/GameAudio.h"
#include "Scene/GuideDirector.h"
#include "UI/OathView.h"
#include "UI/OathBow.h"
#include "UI/MiracleView.h"
#include "UI/SpellView.h"
#include "Oath/ExpeditionClock.h"

#include "Campaign/CampaignConfig.h"
#include "Battle/ArrowRain.h"
#include "Battle/BattleModeProfile.h"
#include "Battle/BattleRules.h"
#include "Battle/EliteRules.h"
#include "Battle/ModifierBalance.h"
#include "UI/LevelBriefingView.h"
#include "Campaign/CampaignCatalog.h"
#include "UI/BattleSettingsPanel.h"
#include "Battle/CoinPickupAnimator.h"
#include "UI/CombatHud.h"
#include "Battle/CombatEffectPool.h"
#include "Battle/ContinuousFireGesture.h"
#include "Battle/EnemyBoltPool.h"
#include "Battle/FireballPool.h"
#include "Progression/GameData.h"
#include "Battle/MonsterBalance.h"
#include "Battle/MonsterAttack.h"
#include "Battle/MonsterGuard.h"
#include "Battle/PlayerArcher.h"
#include "Battle/BattleTutorial.h"
#include "UI/ArcheryView.h"
#include "UI/MonsterView.h"
#include "UI/WallImpactView.h"
#include "Battle/RunBuff.h"
#include "UI/IconView.h"
#include "UI/SettlementView.h"
#include "Battle/SkillAimGesture.h"
#include "Battle/SkillResources.h"
#include "UI/SkillHud.h"
#include "UI/CastleDefenseView.h"
#include "UI/FacilityShowcasePanel.h"
#include "Scene/SandboxSaves.h"
#include "Battle/WaveDirector.h"
#include "axmol.h"

class PanelArt;
class NumberView;
class KingdomWallet;

class UpgradePanel;
class ThreeChoicePanel;
class ModeSelectPanel;
class ModeHomePanel;
class DevelopmentMenuPanel;
class BattlefieldGround;
class CastleWallView;
class IconView;
class WallFacilityView;
enum class DevelopmentMenuEntry;

// 调试内容开关（CMake 选项 -DCG_DEBUG_TOOLS=ON/OFF 注入）：
// 1 = 开发版（调试按钮、ImGui 开发者工具、桌面调试键都可用）；
// 0 = 正式包，上述代码经预处理整块剔除，不编进二进制。
// 不经过 CMake 的兜底默认是开发版（1）。
#ifndef CG_DEBUG_TOOLS
#define CG_DEBUG_TOOLS 1
#endif

class MainScene : public ax::Scene
{
    enum class GameState
    {
        init = 0,
        update,
        pause,
        end,
        menu1,
        menu2,
    };

public:
    bool init() override;
    void update(float delta) override;
#if CG_DEBUG_TOOLS
    void onEnter() override;   // 正式包里这两个 override 只为 ImGui 服务，一并剔除
    void onExit() override;
#endif

    // touch
    void onTouchesBegan(const std::vector<ax::Touch*>& touches, ax::Event* event);
    void onTouchesMoved(const std::vector<ax::Touch*>& touches, ax::Event* event);
    void onTouchesEnded(const std::vector<ax::Touch*>& touches, ax::Event* event);
    void onTouchesCancelled(const std::vector<ax::Touch*>& touches, ax::Event* event);

    // Keyboard
    void onKeyPressed(ax::EventKeyboard::KeyCode code, ax::Event* event);
    void onKeyReleased(ax::EventKeyboard::KeyCode code, ax::Event* event);

    MainScene();
    ~MainScene() override;

private:
    // 战场只有一种构图：伪 2.5D 斜俯视（原作构图）——城墙在底、多车道进攻、城外地形图。
    // 纯侧视角已暂时关闭（运行时代码移除，历史见提交 6ee89d8）。
    // 横竖屏适配不做成两份手工场景：布局全部按当前可见尺寸计算，尺寸变化（旋转/
    // 窗口缩放）时走同一条重建路径重排（微信端将来由 wx.onWindowResize 触发）
    // 按当前可见尺寸重建战场（销毁旧节点重画）。
    void buildBattlefield();

    // ---- 射箭系统 ----
    void beginContinuousFire(ax::Touch* touch); // 按下立即射击，并记录长按瞄准点
    void stopContinuousFire(int touchId = -1); // 抬起/取消/进入模态界面时停止续射
    bool hitMonsterWithArrow(const PlayerArcher::ArrowHit& arrow);
    void aimAndFire();
    bool fireVolley(const ArrowVolley& volley, const PlayerCombatStats& stats);
    PlayerArcher _archer;
    OathView _oathView;
    GameAudio _audio;
    void updateAudio(float dt);
    OathBow _oathBow;
    MiracleView _miracleView;
    oath::Battle _oath;
    oath::ExpeditionClock _expeditionClock;
    std::vector<oath::Contact> _contacts;
    bool _expeditionEnded = false;
    bool _welcomePending = false;
    void advanceBattle(float dt);
    void advanceOath(float dt);
    void takeCommand();
    void invokeMiracle();
    void updateMiracleView(float delta);
    void onOathKill(MonsterInstanceId id, MonsterType type);
    void resetOath(bool continueControl);
    void restoreExpedition();
    void beginOfflineReturn();
    void completeOfflineReturn();
    void showExpeditionResult();
    void launchExpedition();
    void startExpeditionBattle(bool monitor);
    bool canRescueExpedition() const;
    void finishExpeditionStage();
    void updateExpedition();
    void pauseExpedition();
    void resumeExpedition();
    int64_t _pausedAt = 0;
    OathView::WatchStatus watchStatus() const;
    void showOathMonitor();
    bool canReturnToCity() const;
    bool wallCombatVisible() const;
    void showGuardCity(bool animate);
    void enterOathMonitor();
    void handleOathInput(OathView::Input input);
    void refreshBattleHint();
    void updateOathView(float dt);
    ArrowAim _aim;
    ArcheryView _archeryView;
    GuideDirector _guide;
    void updateGuide(float dt);
    GuideSpot cityGuideSpot(GuideTarget step);
    GuideSpot battleGuideSpot(GuideTarget step, const ax::Rect& viewport);
    ax::Rect guideEnemy(const ax::Rect& viewport) const;
    int readyGuideSpell() const;
    BattleTutorial _tutorial;
    TutorialView _tutorialView;
    WallFacilityView* _wallFacilities = nullptr; // 城墙挂点上的设施（魔法塔、火盆、战旗…），战场坐标

    // ---- 调试层（CG_DEBUG_TOOLS=0 时整块不编译，正式包零残留） ----
#if CG_DEBUG_TOOLS
    bool _showLaneLines = false;
    bool _showDepthLines = false;
    bool _showSpawnLine = false;
    PanelArt* _debugLaneLines = nullptr;
    PanelArt* _debugDepthLines = nullptr;
    PanelArt* _debugSpawnLine = nullptr;
    void gotoWave(int offset);             // 调试跳波：offset = ±1（清场但不动血量）

    // ---- 常驻开发面板（ImGui 扩展） ----
    void onImGuiDraw();
    void drawDevelopmentControlTab();
    void drawTuningTab();
    void drawMonsterTuningTab();
    void drawSandboxTab();
    void syncSandboxDraft();
    void sandboxKillAllMonsters();
    void sandboxOpenUpgradePreview();
    void sandboxGotoLevel(int offset);
    bool _sandboxInvincibleWall  = false;
    bool _sandboxInfiniteMana    = false;
    bool _sandboxNoSkillCooldown = false;
    bool _sandboxNoFireCooldown  = false;
    bool _debugPanelParked       = false;
    bool _debugPanelHidden       = false;
    FacilityShowcasePanel _showcase;  // 「展台」页：一键摆出全部城墙设施、调出各级熔岩
    ax::Vec2 _debugPanelSavedPos = ax::Vec2::ZERO;
    std::string _plannerWorkbenchMessage;
    int _monsterTuningType       = 0;
    int _monsterTuningDirtyType  = -1;
    DebugPlayerData _sandboxDraft;
    SandboxSaves _sandboxSaves;
#endif
    void clearField();  // 全部对象池回收（重开与调试跳波共用）
    ContinuousFireGesture _continuousFire;

    // ---- 怪物系统 ----
    // 简单状态机：走（沿车道向城墙推进）→ 攻击（到墙啃咬扣血）→ 死（回池）
    enum class MonsterState
    {
        Walk,
        Attack,
        Dead,
    };
    // 怪物 = 池中的一个槽位。Prefab 思想的裸实现：定义一个"模板"（外观+行为），
    // 需要时从池里取一个实例按模板初始化，而不是每次 new 一个新对象
    struct Monster
    {
        MonsterInstanceId instanceId = 0;  // 每次出生更换，弹丸不能误伤池中复用后的对象
        CombatAbilities abilities;
        ResearchEnemyStatus researchStatus;
        MonsterView* node = nullptr;    // 外观（池化复用；出生时按类型选图集帧，脚底为节点原点）
        int lane           = 0;         // 车道编号（统一数据模型：车道 + 推进）
        ax::Vec2 previousPosition;      // 本帧移动前的位置，供箭矢连续碰撞使用
        ax::Vec2 velocity;              // 实际行进速度，排除短暂击退
        bool interceptsArrows() const
        {
            return active && state != MonsterState::Dead && !ghostHidden;
        }
        ax::Vec2 targetPos;             // 推进终点（出生点+同一份抖动，保证走直线不纠偏）
        ax::Vec2 wanderTarget;          // 游荡航点（飞行怪专用：攻击期间持续飞往的下一个点）
        float wanderPhase    = 0.0f;    // 游荡摆动相位（正弦摆动的累加器，让轨迹带弧度）
        float maxHp         = 1.0f;    // 出生时的实际血量上限
        float knockbackFactor = 1.0f; // 出生时固化的受击退系数
        int coinDrop        = 1;       // 出生时固化的金币掉落
        MonsterGuard guard;
        float ghostTimer     = 0.0f;    // 幽灵怪隐身周期计时
        bool  ghostHidden    = false;   // 幽灵怪当前是否隐身（隐身时箭打不中，AOE 照吃）
        float breathPhase    = 0.0f;    // 呼吸动画相位；每次出生随机，避免怪群同步起伏
        float breathSpeed    = 2.5f;    // 呼吸相位速度（弧度/秒），出生时随机
        float speed        = 70.0f;     // 出生时由类型随机速度或出怪组指定速度固化
        float bodyR        = 11.0f;     // 体型半径（随类型缩放，命中判定也用它）
        MonsterType type   = MonsterType::Normal;
        MonsterState state = MonsterState::Walk;
        MonsterReach reach;
        MonsterAttack attack;
        int actionPower       = 5;       // 伤害/治疗量/召唤数量，出生时从怪物参数固化
        float slowTimer      = 0.0f;    // 冰冻剩余时间（>0 时移速打折扣，技能系统）
        float stunTimer      = 0.0f;    // 麻痹剩余时间（>0 时不能移动不能攻击，闪电技能）
        ax::Vec2 knockbackDirection;    // 指向远离城墙的单位向量
        float knockbackRemaining = 0.0f;  // 尚未平滑结算的击退距离
        float hp            = 1.0f;    // 当前血量；整点箭伤仍能命中小数血量
        IconView* slowMark = nullptr;    // 冰冻标记（蓝环，挂在怪节点上，减速时可见）
        IconView* stunMark = nullptr;    // 麻痹标记（黄电纹，麻痹时可见）
        // ---- 精英词缀（出生时固化；None = 普通怪）----
        EliteAffix affix     = EliteAffix::None;
        float sinceDamage    = 0.0f;    // 再生：距上次受伤的秒数
        bool commanded       = false;   // 号令：本帧是否在号令精英的范围内
        IconView* affixMark  = nullptr; // 词缀标记（精英才显示）
        IconView* commandAura = nullptr; // 号令光环（只有号令精英显示，半径取自配表）
        bool active        = false;
    };
    void initMonsterPool();
    // 按波次配置放一只怪（lane=-1 随机车道；from=出生方向）
    void spawnMonster(MonsterType type, int lane, const std::string& from, bool aligned = false,
                      float configuredSpeed = 0.0f, EliteAffix affix = EliteAffix::None);
    // 战中生怪入口：分裂怪的子体、召唤怪的召唤物都走这（在指定位置直接激活）
    void spawnMinion(MonsterType type, const ax::Vec2& pos);
    Monster* allocMonster();  // 从池里找一个空槽，找不到返回 nullptr
    // 槽位初始化：类型数值/外观/状态复位全在这里——两个生怪入口共用，不重复写
    void setupMonster(Monster& m, MonsterType type, const ax::Vec2& spawnPos, const ax::Vec2& targetPos,
                      float configuredSpeed = 0.0f, EliteAffix affix = EliteAffix::None);
    void applyMonsterSkin(Monster& m);    // 按类型（和护盾状态）选外观帧（槽位与外观分离）
    void advanceAirborne(Monster& m, float delta, float moveScale);
    void releaseMonsterAction(Monster& m);
    void updateMonsters(float delta);     // 每帧驱动移动/攻击/死亡
    ax::Vec2 laneSpawnPos(int lane) const;  // 车道 → 出怪位置
    ax::Vec2 laneWallPos(int lane) const;   // 车道 → 城墙目标点
    int laneCount() const;                  // 有效车道数
    ax::Vec2 pickFlyerWaypoint() const;     // 飞行怪游荡航点：远区空域内随机取一点
    void applyKnockback(Monster& m, float sourceDistance);  // 箭命中后按怪物抗性排队平滑位移

    // ---- 关卡变化：精英词缀、战场规则、挑战目标（实现在 MainSceneModifiers.cpp）----
    // 强度取自 modifiers.json，关卡选用哪个取自 waves.json；只有闯关模式会有。
    void applyLevelModifiers();              // 开局：规则生效、展示关卡横幅（关卡名、章节、战场规则）
    void clearLevelModifiers();              // 回到无规则状态（核心、无尽、离开战斗）
    void updateLevelModifiers(float delta);  // 每帧：横幅淡出与开战前停顿、规则状态行
    void setupElite(Monster& m, EliteAffix affix);       // 出生时挂词缀（含 Boss 一律不挂）
    void updateEliteMonsters(float delta);               // 再生、号令范围、标记与光环
    void spawnReinforcements(size_t waveIndex);          // 精英增援：每波开始额外出精英
    int attackPower(const Monster& m) const;             // 行动力，号令范围内更高
    float movementScale(const Monster& m) const;         // 号令范围内更快
    std::string ruleStatusLine() const;
    BattleRule _rule = BattleRule::None;
    ModifierBalance _modifiers;
    LevelBriefingView _briefing;
    int _flankOrdinal = 0;        // 双翼夹击：本关出生线出怪的序号
    float _briefingHold = 0.0f;   // 开战前展示关卡横幅的时间，期间不出怪

    std::vector<Monster> _monsterPool;
    MonsterInstanceId _nextMonsterInstanceId = 0;
    Monster* livingMonster(MonsterInstanceId id);
    MonsterBalance _monsterBalance;
    int _wallHP    = 100;           // 城墙当前血量
    int _wallMaxHP = 100;           // 本局开战时固化的城墙上限
    void resolveWallStrike(const WallStrike& impact);
    void damageWall(int dmg, MonsterInstanceId source = 0, DamageKind kind = DamageKind::Attack,
                    std::optional<float> contactX = {});

    // ---- 共享战斗 HUD：玩法核心 / 闯关 / 肉鸽共用 ----
    void refreshCombatHUD();
    bool isCombatHudPoint(const ax::Vec2& point) const;
    void openBattleSettings();
    void closeBattleSettings();
    void returnHome();                  // 放弃本局回到本玩法的主页（闯关是镜头回城，其余回各自菜单）
    void restartRun();                  // 重开本局：闯关重打当前关，其余重新开始
    BattleSettingsPanel _battleSettings;
    CombatHud _combatHud;

    // ---- 结算与经济（M1）----
    // 奖励规则与持久化归 GameData；场景只负责展示和触发结算。
    void initEconomyUI();
    void layoutEconomyUI(const ax::Vec2& origin, float right, float top);
    void refreshEconomyHUD();
    void updateCoinPickups(float delta);
    void clearCoinPickups();
    void showSettlement(bool victory);
    void presentSettlement(const SettlementSummary& result, bool victory,
                           const char* rewardName = "");
    void offerRunBuff();
    void chooseRunBuff(RunBuffId id);
    void offerCampaignReward(int stage);
    void chooseCampaignReward(CampaignRewardId id);
    void refreshRunBuffHUD();
    PlayerCombatStats currentCombatStats() const;
    void showEntryMenu();
    void showModeSelect();
    void showCampaignMenu(bool animateReturn = false);
    void positionCampaignCity(bool animate);
    void hideCampaignMenu();
    bool isCampaignCityMenuOpen() const;
    void setCombatControlsVisible(bool visible);
    void showRoguelikeMenu();
    void showCurrentModeMenu();
    void selectMode(GameMode mode);
    bool offerSummons();
    void beginCampaignBattle(bool answered = false);
    // 三种玩法共用一条开局路径：重置战场 → 按档案取波次 → 刷新界面。差别只在 _mode 档案里。
    void startRun(bool answered = false);      // 从当前玩法的起点开局（闯关取主城里的下一关）
    void launchRun(bool continueControl = false);     // 开局公共路径：清场、取波次、刷新界面
    void configureWaves();
    void refreshWallPlaque();
    void resetBattleForRun();
    void prepareEndlessWave(int waveNumber);
    void advanceEndlessWave();
    KingdomWallet* _battleWallet = nullptr;
    CoinPickupAnimator _coinPickups;
    SettlementView _settlementView;
    UpgradePanel* _upgradePanel         = nullptr;
    ThreeChoicePanel* _choicePanel      = nullptr;
    ModeSelectPanel* _modeSelectPanel   = nullptr;
    ModeHomePanel* _campaignMenuPanel   = nullptr;
    CastleWallView* _castleWall         = nullptr;  // 三种玩法共用的城墙，随共享世界转场
    bool _campaignTransitioning         = false;
    bool _guardingFromCity = false;  // 王城可操作，当前战斗或整队仍在推进。
    ModeHomePanel* _roguelikeMenuPanel  = nullptr;
#if CG_DEBUG_TOOLS
    void showDevelopmentMenu();
    void selectDevelopmentMode(DevelopmentMenuEntry entry);
    DevelopmentMenuPanel* _developmentMenuPanel = nullptr;
#endif
    ax::Label* _runBuffLabel            = nullptr;
    RunBuffModel _runBuffs;
    CampaignRewardModel _campaignRewards;
    std::optional<SettlementSummary> _pendingSettlement;
    const BattleModeProfile* _mode      = &profileFor(GameMode::Campaign);  // 本局玩法档案，由启动方式选定
    int _endlessWaveNumber              = 0;
    int _endlessCompletedWaves          = 0;

    EnemyBoltPool _enemyBolts;
    WallImpactView _wallImpacts;

    // ---- 技能系统（M1：AOE 火球 / 冰冻减速 / 箭雨）----
    // 三段结构：技能按钮（HUD）→ 瞄准模式（点战场选落点）→ 释放结算。
    // 学习点：① 冷却+耗蓝双资源 ② AOE=落点圆 vs 怪身圆的距离判定
    //         ③ 特效由 CombatEffectPool 管理对象池和独立层级
    enum class SkillType
    {
        Fireball = 0,  // AOE 直伤
        Freeze,        // 范围减速
        ArrowRain,     // 持续多段点杀
        Lightning,     // 主目标点杀 + 范围概率麻痹（原作电系 1 阶）
        Count,
    };
    static constexpr int SKILL_COUNT = static_cast<int>(SkillType::Count);
    static_assert(SKILL_COUNT == SkillResources::COUNT);

    void tryAimSkill(int index);                               // 点按钮：进入/切换/取消瞄准
    void clearSkillAim();
    bool isSkillAvailable(SkillId id) const;                   // 核心验证恢复基线技能，不改存档
    void castSkill(const ax::Vec2& pos);                       // 瞄准模式下点战场：释放
    void updateSkills(float delta);                            // 每帧：回蓝/冷却/弹道/特效
    void refreshSkillHUD();                                    // 从规则状态刷新技能表现
    void killMonster(Monster& m);                              // 击杀统一入口（进 Dead 态）
    bool damageMonster(Monster& m, int dmg, DamageKind kind = DamageKind::Attack,
                       CombatSource source = CombatSource::Player, const char* directSpell = nullptr);

    void configureResearchBattle();
    void layoutResearchBattle(const ax::Vec2& origin, const ax::Size& size);
    void refreshCampaignFacilities();
    void updateResearchBattle(float delta);
    void resolveResearchBurst(const SpellBurst& burst);
    std::string equippedSpellName(int slot) const;
    bool _researchBattle = false;
    ResearchSpellLoadout::Slots _battleSpells{};
    std::array<SpellLevel, ResearchSpellLoadout::COUNT> _battleSpellStats{};
    ResearchSpellCasts _researchCasts;
    SpellView _spellView;
    CastleDefenseModel _castleDefense;
    CastleDefenseView _castleDefenseView;
    SkillResources _skillResources;
    SkillAimGesture _skillAim;
    void updateAimIndicator(const ax::Vec2& pos);  // 重画指示圈并移到指定位置
    void hideAimIndicator();
    SkillHud _skillHud;

    // 火球弹体：抛物线飞行（lerp + 拱高），到点爆炸结算 AOE
    FireballPool _fireballs;

    ArrowRain _arrowRain;

    // 通用特效池：爆炸扩散环 / 冰冻区域 / 箭雨落痕，全是"活 N 秒自动归池"的临时图形
    CombatEffectPool _effects;

    // ---- 闯关模式（JSON 只读配置 + 独立运行时状态）----
    // 每组运行状态单独存：配置保持只读（同一波可以反复重打）
    void activateLevel(size_t index, bool announceUnlocks);
    const LevelConfig& currentLevel() const;
    void showSkillUnlocks(const std::vector<SkillId>& skills);
    void beginWave(size_t index);        // 开始某一波（重置该波运行时状态）
    void updateWaves(float delta);       // 每帧驱动波次状态机
    ax::Vec2 groupSpawnPos(const std::string& from, int lane) const;  // 按出生方向算出生点

    WaveDirector _waveDirector;
    size_t _levelIndex   = 0;

    GameState _gameState                            = GameState::init;
    ax::EventListenerTouchAllAtOnce* _touchListener = nullptr;
    ax::EventListenerKeyboard* _keyboardListener    = nullptr;
    int _sceneID                                    = 0;
    ax::Node* _worldRoot                            = nullptr;  // 城内与战场共享的连续世界
    ax::Node* _projectiles                           = nullptr;  // 圣箭、火球和塔弹共用的出墙层
    ax::Node* _battleRoot                           = nullptr;  // 战斗局部坐标，从城墙处展开俯视地面
    PanelArt* _worldBackdrop                    = nullptr;
    ax::Node* _battlefield                          = nullptr;
    BattlefieldGround* _ground                      = nullptr;  // 战场背景层（_battlefield 的子节点）：地面、河岸、装饰
    // 记录上次布局时的可见尺寸，尺寸变化（旋转/窗口缩放）时自动重排战场
    ax::Size _lastVisibleSize                       = ax::Size::ZERO;
};


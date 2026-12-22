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

#include "Scene/MainScene.h"
#include "UI/PanelArt.h"

#include "Battle/BattleFrames.h"
#include "Scene/BattlefieldArt.h"
#include "Scene/BattlefieldGround.h"
#include "UI/BattleHudLayout.h"
#include "Scene/CastleWallArt.h"
#include "Scene/CastleWorldLayout.h"
#include "UI/CastleWallView.h"
#include "UI/IconView.h"
#include "UI/NumberView.h"
#include "UI/WallFacilityView.h"
#if CG_DEBUG_TOOLS
#    include "App/PlannerWorkbench.h"
#    include "UI/DevelopmentMenuPanel.h"
#endif
#include "Progression/GameData.h"
#include "UI/ModeHomePanel.h"
#include "UI/ModeSelectPanel.h"
#include "UI/ThreeChoicePanel.h"
#include "UI/UpgradePanel.h"
#include "Scene/WallSupplyArt.h"
#include "UI/SupplyCrateView.h"

#if CG_DEBUG_TOOLS
#    include "ImGui/ImGuiPresenter.h"  // 引擎扩展：手感调优面板（正式包剔除）
#endif

#include <algorithm>  // std::max
#include <array>
#include <cfloat>     // FLT_MAX（闪电找最近主目标）
#include <cmath>      // std::ceil
#include <cstdlib>    // rand / srand
#include <ctime>      // time

using namespace ax;
#if CG_DEBUG_TOOLS
USING_NS_AX_EXT;
#endif

// 场景实例计数（模板自带，调试用：每创建一个场景 +1，析构时置 -1）
static int s_sceneID = 1000;

// ---------------------------------------------------------------------------
// 战场布局常量（单位：设计分辨率比例，不是绝对像素！）
//
// 战场只有一种构图：伪 2.5D 斜俯视（原作构图）——城墙在底部窄边、出怪线在顶部窄边，
// 怪物沿多车道（纵排）上→下推进；地形道路按透视向远处收窄。
// 纯侧视角（底部一条地面、左侧灰色房子）已暂时关闭，运行时代码已移除，历史见提交 6ee89d8。
//
// 横竖屏适配原则：不做两份手工场景。所有布局都按【当前可见尺寸】计算，
// 尺寸变化（手机旋转 / 桌面窗口缩放）时走同一条 buildBattlefield 重建路径。
// 微信端将来在 game.json 放开方向后，由 wx.onWindowResize 触发同一机制。
//
// 为什么用比例：设计分辨率 720x1280，但 SHOW_ALL 策略下瘦长屏可见高度更大
// （模拟器 iPhone 12/13 Pro 可见 720x1558）。用比例布局，任何屏幕比例下
// 城墙、出怪线、车道的相对位置都一致 —— 这就是"分辨率适配"的第一课。
// ---------------------------------------------------------------------------
namespace
{
// 出怪线位置占可见区域的比例（对面窄边）
constexpr float SPAWN_RATIO = 0.96f;
constexpr int LANE_COUNT    = FORMATION_LANE_COUNT;  // 横排配置与战场车道共用同一容量
// 调试用的纵深分段数
#if CG_DEBUG_TOOLS
constexpr int GROUND_BANDS = 3;
#endif

// ---- 怪物系统 ----
constexpr int   MONSTER_POOL_SIZE     = 48;     // 对象池容量：同时在屏怪物上限（怪群）
// 类型血量/速度/体型/行为数值统一归 MonsterBalance，场景只保留行为规则与表现常量。
constexpr float MONSTER_BREATH_SCALE_X = 0.04f;   // 横向 ±4%，与纵向反相形成挤压/伸展
constexpr float MONSTER_BREATH_SCALE_Y = 0.08f;   // 纵向 ±8%，约 4px 峰谷差，缩放后仍清晰可见
constexpr float MONSTER_BREATH_SPEED_MIN = 2.0f;  // 呼吸相位速度下限（弧度/秒）
constexpr float MONSTER_BREATH_SPEED_MAX = 3.0f;  // 呼吸相位速度上限
constexpr float KNOCKBACK_TRAVEL_SPEED = 480.0f;  // 击退平滑位移速度，避免命中瞬移
constexpr float MAX_QUEUED_KNOCKBACK   = 120.0f;  // 高频连射时限制待结算位移，防止推出战场
constexpr float BOMBER_FX_RADIUS      = 60.0f;  // 自爆特效半径（纯表现，伤害只打城墙）
// 飞行怪：游击手——进场后在远区空域持续游荡（航点随机+正弦摆动出曲线），
// 攻击严格按间隔计时，移动不打断计时——频率稳定，走位飘忽
constexpr float FLYER_SWAY_AMP         = 55.0f;  // 游荡正弦摆动幅度（像素/秒，越大轨迹越飘）
constexpr float FLYER_SWAY_FREQ        = 4.0f;   // 摆动频率（弧度/秒）
constexpr float FLYER_WINDUP           = 0.5f;   // 攻击前摇（秒）：悬停蓄力，看得见的前摇提示
// 治疗怪：跟在怪群后方，周期性给周围友军回血——逼玩家越过前排点杀后排
constexpr float HEALER_RADIUS          = 110.0f; // 治疗半径
// 分裂怪：死后分裂成两只小快怪——克单点箭，怕 AOE（火球一锅端）
constexpr float SPLIT_CHILD_OFFSET     = 28.0f;  // 子体出生横向偏移
// 狂暴怪：血越少跑得越快——要么集火秒掉，要么留到最后处理
constexpr float RAGER_SPEED_BOOST      = 1.2f;   // 空血时额外加速比例（+120%）
// 幽灵怪：周期性隐身，隐身时箭打不中（AOE 技能照吃）——逼玩家掐时机或留蓝
constexpr float GHOST_SHOW_TIME        = 2.5f;   // 显形时长（秒）
constexpr float GHOST_HIDE_TIME        = 1.8f;   // 隐身时长（秒）
// 召唤怪：站远区周期性召唤小怪——不集火就越打越多
// 护符怪：一次性全能护盾（挡任何攻击一次）+ 高速——必须优先处理的冲锋手
// Boss：自由飞（游荡复用飞行怪机制）、厚血、前摇后扇形三连发
constexpr float BOSS_WINDUP            = 1.2f;   // 大招前摇（秒，长前摇=玩家的输出窗口）
constexpr int   BOSS_BOLT_COUNT        = 3;      // 扇形弹丸数
constexpr float BOSS_BOLT_SPREAD       = 90.0f;  // 扇形横向间距（像素）
// ---- 敌方弹丸 ----

// ---- 技能系统（M1）----
// 技能效果数值；法力与冷却由 SkillResources 管理。
// 火球
float FIREBALL_RADIUS            = 90.0f;   // ② 爆炸半径（ImGui 可调）
// 冰冻
constexpr float FREEZE_RADIUS    = 110.0f;  // 冰冻半径
constexpr float FREEZE_DURATION  = 3.0f;    // 减速持续（秒）
float FREEZE_SLOW                = 0.35f;   // ③ 减速后移速比例（ImGui 可调）
// 箭雨
// 闪电（原作电系 1 阶）：主目标点杀 + 范围概率麻痹
constexpr float LIGHTNING_RADIUS   = 80.0f;   // 麻痹生效半径
constexpr float LIGHTNING_DIRECT_R = 30.0f;   // 直击半径：雷只劈中心点，劈中才有主目标击杀
float LIGHTNING_STUN_CHANCE        = 0.8f;    // ④ 麻痹概率（ImGui 可调）
constexpr float LIGHTNING_STUN_TIME= 2.0f;    // 麻痹时长（秒）
constexpr float STUN_SLOW          = 0.15f;   // 麻痹时移速比例：大幅下降但仍能蠕动
// 池容量与层级
// ---- 经济 HUD / 结算层（纯表现尺寸，奖励数值归 GameData）----

float obliqueWallTop(const Vec2& origin, const Size& visibleSize)
{
    return origin.y + castle_world_layout::obliqueWallTop(visibleSize);
}

std::array<Rect, 2> wallSupplyRects(const Vec2& origin, const Size& visibleSize)
{
    const float supplyW = std::min(88.0f, visibleSize.width * 0.125f);
    const float supplyH = std::min(34.0f, castle_world_layout::platformDepth(visibleSize) * 0.40f);
    const float supplyY = obliqueWallTop(origin, visibleSize) -
                          castle_world_layout::platformDepth(visibleSize) + 26.0f;
    const float edgeInset = std::min(4.0f, visibleSize.width * 0.006f);
    return {Rect(origin.x + edgeInset, supplyY, supplyW, supplyH),
            Rect(origin.x + visibleSize.width - edgeInset - supplyW,
                 supplyY, supplyW, supplyH)};
}

}  // namespace

// on "init" you need to initialize your instance
bool MainScene::init()
{
    //////////////////////////////
    // 1. super init first
    if (!Scene::init())
    {
        return false;
    }

    std::string monsterConfigError;
    const std::string monsterConfig = FileUtils::getInstance()->getStringFromFile("config/monsters.json");
    if (!_monsterBalance.loadFromJson(monsterConfig, &monsterConfigError))
    {
        AXLOGE("[CampaignBalance] monsters.json load failed: {}", monsterConfigError);
        return false;
    }

    // 精英词缀与战场规则的强度：配表损坏时保留与生产配表一致的内置默认值，不阻止进入游戏。
    std::string modifierConfigError;
    if (!_modifiers.loadFromJson(FileUtils::getInstance()->getStringFromFile("config/modifiers.json"),
                                 &modifierConfigError))
        AXLOGW("[Campaign][Modifiers] modifiers.json invalid, using built-in defaults: {}", modifierConfigError);

    // 玩家钱包和成长存档在 GameData 构造时加载；新一局从当前城墙上限开始。
    _wallMaxHP = GameData::getInstance().wallMaxHealth();
    _wallHP    = _wallMaxHP;
    _worldBackdrop = PanelArt::create();
    addChild(_worldBackdrop, -1);
    _worldRoot = Node::create();
    addChild(_worldRoot, 0);
    _battleRoot = Node::create();
    _worldRoot->addChild(_battleRoot, 1);
    // 城墙设施（战场坐标，画在战场之上、弓之下）：魔法塔由城防成长放上去，火盆、战旗是默认陈设。
    _wallFacilities = WallFacilityView::create();
    _worldRoot->addChild(_wallFacilities, 2);
    for (const auto& dressing : wall_facility::defaultDressing())
        _wallFacilities->place(dressing.slot, dressing.kind);
    _castleDefenseView.init(_battleRoot, _wallFacilities);
    // 熔岩带变了（升级、布局、展台预览），背景要跟着为河道留位置、重画河岸。
    _castleDefenseView.setBandListener([this](const Rect& band) {
        if (_ground) _ground->setMoat(band);
    });
#if CG_DEBUG_TOOLS
    _showcase.bind(_wallFacilities, &_castleDefenseView);
#endif
    initEconomyUI();
    // 三种玩法共用的城墙：放在主城面板之后，画在它上面；战斗时主城面板隐藏，城墙仍在。
    _castleWall = CastleWallView::create();
    _worldRoot->addChild(_castleWall, 0);
    _coinPickups.init(_battleRoot);
    _combatHud.init(this);
    _briefing.init(this);
    _battleSettings.init(this);
    // 技能栏同理：必须先于 buildBattlefield 创建（布局重排在重建战场时统一做）
    _skillHud.init(this, _battleRoot);

    /////////////////////////////
    // 3. 建立共用世界中的战场背景、城墙和设施。
    buildBattlefield();

    /////////////////////////////
    // 4. 射箭系统 + 怪物系统：对象池都在 init 时一次性建好（第一天就上，别后补）
    _archer.init(_battleRoot);
    _archer.refreshLoaded(currentCombatStats());
    initMonsterPool();
    _enemyBolts.init(_battleRoot);
    _fireballs.init(_battleRoot);
    _effects.init(_battleRoot);
    srand((unsigned int)time(nullptr));  // 随机车道用（真随机源，调试期足够）

    /////////////////////////////
    // 5. 波次管理：JSON 数据驱动（改波次配置不用碰代码）
    /////////////////////////////
    // 5b. （技能栏已在第 2 步创建——buildBattlefield 会统一重排它的位置）

    /////////////////////////////
    // 5. 输入监听：触摸射箭，键盘桌面调试用
    _touchListener                 = EventListenerTouchAllAtOnce::create();
    _touchListener->onTouchesBegan = AX_CALLBACK_2(MainScene::onTouchesBegan, this);
    _touchListener->onTouchesMoved = AX_CALLBACK_2(MainScene::onTouchesMoved, this);
    _touchListener->onTouchesEnded = AX_CALLBACK_2(MainScene::onTouchesEnded, this);
    _touchListener->onTouchesCancelled = AX_CALLBACK_2(MainScene::onTouchesCancelled, this);
    _eventDispatcher->addEventListenerWithSceneGraphPriority(_touchListener, this);

#if CG_DEBUG_TOOLS
    // 键盘监听只在开发版注册：桌面调试键（R 重开、Q/E 波次、T 调参、U 升级页）
    _keyboardListener                = EventListenerKeyboard::create();
    _keyboardListener->onKeyPressed  = AX_CALLBACK_2(MainScene::onKeyPressed, this);
    _keyboardListener->onKeyReleased = AX_CALLBACK_2(MainScene::onKeyReleased, this);
    _eventDispatcher->addEventListenerWithFixedPriority(_keyboardListener, 11);
#endif

    // scheduleUpdate() is required to ensure update(float) is called on every loop
    scheduleUpdate();

    showEntryMenu();

    return true;
}

// ---------------------------------------------------------------------------
// 城内与战场上下相接；战斗坐标定义在 _battleRoot 内。
// 镜头转场只平移 _worldRoot，不改波次、弹道和碰撞所用的战斗局部坐标。
// 切换视角或旋转时只重建战场容器，城内与固定 HUD 分别保留。
// ---------------------------------------------------------------------------
void MainScene::buildBattlefield()
{
    clearCoinPickups();
    // 已装填的真实箭属于旧弓的子节点；先取回场景池，再销毁旧战场。
    _archer.clear();
    _archer.removeBow();
    if (_wallBowStation)
        _wallBowStation->removeFromParent();
    _wallBowStation = nullptr;
#if CG_DEBUG_TOOLS
    _debugLaneLines = nullptr;
    _debugDepthLines = nullptr;
    _debugSpawnLine = nullptr;
#endif
    if (_battlefield)
    {
        _battleRoot->removeChild(_battlefield);
        _battlefield = nullptr;
        _ground = nullptr;
    }
    _battlefield      = Node::create();
    _battleRoot->addChild(_battlefield, 0);

    // 坐标系约定：原点在左下角，x 向右，y 向上（和浏览器 DOM 相反！）
    auto visibleSize  = _director->getVisibleSize();
    auto origin       = _director->getVisibleOrigin();
    _lastVisibleSize  = visibleSize;  // 记录本次布局尺寸，供旋转/缩放检测
    _battleRoot->setPosition(Vec2::ZERO);
    const float right = origin.x + visibleSize.width;
    const float top   = origin.y + visibleSize.height;
    _worldBackdrop->clear();
    _worldBackdrop->fill(origin, Vec2(right, top),
                                 Color4F(0.40f, 0.51f, 0.38f, 1.0f));

#if CG_DEBUG_TOOLS
    // 高缩放比设备上的调试虚线用实体矩形绘制，避免细线被抗锯齿吞掉。
    const float dash = 26.0f, gap = 16.0f, lineW = 6.0f;
#endif

    // 布局重建后战场几何变了，在场怪物与其他弹体全部回收（回池，不销毁）
    for (auto& m : _monsterPool)
    {
        m.active = false;
        m.node->setVisible(false);
    }
    _enemyBolts.clear();
    // 技能侧：飞行中火球/特效/待落箭雨一并回收（蓝量、冷却保留）
    _fireballs.clear();
    _researchCasts.clear();
    _castleDefense.clearProjectiles();
    _castleDefenseView.clearProjectiles();
    _effects.clear();
    _arrowRain.clear();
    _aimingSkill = -1;
    _aimDragging = false;
    _skillHud.hideIndicator();

    // ==================== 伪 2.5D 斜俯视（原作构图） ====================
    // 城墙在底（横条），地面在上；怪物从顶缘按车道推进
    const float wallTop = obliqueWallTop(origin, visibleSize);
#if CG_DEBUG_TOOLS
    const float spawnY  = origin.y + visibleSize.height * SPAWN_RATIO;
#endif

    // 地形只负责视觉；怪物仍按原战斗坐标移动与排序。
    // 背景层包办地面、远处的雾、装饰和熔岩河的河岸：有熔岩时背景为河道留出位置并画好河岸，
    // 熔岩带变化时由下面登记的回调重画（见 init 里的 setBandListener）。
    _ground = BattlefieldGround::create();
    _ground->layout(origin, visibleSize, wallTop, _castleDefenseView.lavaBand());
    _battlefield->addChild(_ground, 0);

#if CG_DEBUG_TOOLS
    _debugDepthLines = PanelArt::create();
    for (int i = 1; i < GROUND_BANDS; ++i)
    {
        const float y = wallTop + i * (top - wallTop) / GROUND_BANDS;
        _debugDepthLines->fill(Vec2(origin.x, y - 1.5f),
                                         Vec2(right, y + 1.5f),
                                         Color4F(0.90f, 0.79f, 0.42f, 0.85f));
    }
    _debugDepthLines->setVisible(_showDepthLines);
    _battlefield->addChild(_debugDepthLines, 2);

    // 车道：LANE_COUNT 条纵向分隔（怪物沿车道上→下推进，原作就是多车道出怪）
    _debugLaneLines = PanelArt::create();
    const float laneW = visibleSize.width / LANE_COUNT;
    for (int i = 1; i < LANE_COUNT; ++i)
    {
        float x = origin.x + i * laneW;
        _debugLaneLines->fill(Vec2(x - 1.5f, wallTop),
                                        Vec2(x + 1.5f, top),
                                        Color4F(0.90f, 0.79f, 0.42f, 0.7f));
    }
    _debugLaneLines->setVisible(_showLaneLines);
    _battlefield->addChild(_debugLaneLines, 2);
#endif

    // 城墙：三种玩法共用同一座城堡城墙（CastleWallView），随共享世界一起转场；
    // 它的坐标是“城内坐标”，节点放在 -cityPanDistance 处，墙顶平台正好落在战场底部。
    _castleWall->layout(origin, visibleSize);
    _castleWall->setPosition(Vec2(0.0f, -castle_world_layout::cityPanDistance(visibleSize)));
    const float platformBase = wallTop - castle_world_layout::platformDepth(visibleSize);
    const float centerX = (origin.x + right) * 0.5f;

    // 墙顶的设施挂点随可见区域和墙的远端边缘摆放；必须先于 layoutResearchBattle（它要用塔台上的发射点）。
    _wallFacilities->layout(Rect(origin, visibleSize), wallTop);

    // 低矮石座落在墙顶平面上，与内侧墙垛留出间距。
    const float mountY = platformBase + 54.0f;
    const float baseY = platformBase + 44.0f;
    _wallBowStation = IconView::create();
    _wallBowStation->show(castle_wall_art::FRAME_BOW_STATION);
    _wallBowStation->setPosition(Vec2(centerX, baseY));
    _worldRoot->addChild(_wallBowStation, 2);
    _archer.placeBow(_worldRoot, Vec2(centerX, mountY), 0.0f, 1.45f, 3);

#if CG_DEBUG_TOOLS
    // 出怪线（顶）：横向红色虚线，贯穿全宽
    _debugSpawnLine = PanelArt::create();
    for (float x = origin.x; x + dash <= right; x += dash + gap)
    {
        _debugSpawnLine->fill(Vec2(x, spawnY), Vec2(x + dash, spawnY + lineW),
                                        Color4F(0.9f, 0.15f, 0.15f, 1.0f));
    }
    _debugSpawnLine->setVisible(_showSpawnLine);
    _battlefield->addChild(_debugSpawnLine, 2);
#endif

    // 新战场初始即处于装填完成状态；箭数跟随当前多重箭属性。
    _archer.refreshLoaded(currentCombatStats());

    _skillHud.layout(origin, visibleSize);
    layoutResearchBattle(origin, visibleSize);
    layoutEconomyUI(origin, right, top);
    _combatHud.layout(origin, visibleSize, wallSupplyRects(origin, visibleSize));
    _briefing.layout(origin, visibleSize);
    _battleSettings.layout(origin, visibleSize);
    if (_campaignMenuPanel && _campaignMenuPanel->isVisible())
        _campaignMenuPanel->setPosition(Vec2(0.0f, -ModeHomePanel::cityPanDistance(visibleSize)));
    if (isCampaignCityMenuOpen())
    {
        if (_campaignTransitioning)
        {
            _worldRoot->stopAllActions();
            _campaignTransitioning = false;
        }
        const float pan = ModeHomePanel::cityPanDistance(visibleSize);
        _battleRoot->setVisible(false);
        _worldRoot->setPosition(Vec2(0.0f, pan));
    }
    else
    {
        _battleRoot->setVisible(true);
        _worldRoot->setPosition(Vec2::ZERO);
    }
    // 战场重建回收了在场怪物（见函数开头）→ 重打当前波。
    // 配置是只读的，重置运行时状态即可；AllClear（全部打完）就不重开了
    if (!_settlementView.isVisible() && (!_choicePanel || !_choicePanel->isVisible()) &&
        (!_upgradePanel || !_upgradePanel->isVisible()) &&
        (!_modeSelectPanel || !_modeSelectPanel->isVisible())
#if CG_DEBUG_TOOLS
        && (!_developmentMenuPanel || !_developmentMenuPanel->isVisible())
#endif
        && !isCampaignCityMenuOpen()
        && (!_roguelikeMenuPanel || !_roguelikeMenuPanel->isVisible())
        && !_waveDirector.waves().empty() &&
        (_waveDirector.state() == WaveDirector::State::Spawning ||
         _waveDirector.state() == WaveDirector::State::Resting))
    {
        // 重建会清掉场上怪并重播当前波，先回滚到本波起点，避免重复击杀刷金币。
        GameData::getInstance().rewindToCheckpoint();
        refreshEconomyHUD();
        beginWave(_waveDirector.index());
    }

    AXLOGD("战场已重建，可见尺寸=({:.0f}, {:.0f})", visibleSize.width, visibleSize.height);
}

// ---------------------------------------------------------------------------
// 共享战斗血条：只读取本局战斗状态，不持有生命规则。
// 缩小的城墙血条与蓝条在屏幕左下角；Boss 条留在战场上沿。
// ---------------------------------------------------------------------------
bool MainScene::isCombatHudPoint(const Vec2& point) const
{
    return _combatHud.containsPoint(point, _skillHud.manaRect());
}

void MainScene::refreshCombatHUD()
{
    const bool battleVisible = _gameState == GameState::update || _battleSettings.isVisible();
    _battleSettings.setButtonVisible(_gameState == GameState::update && !_battleSettings.isVisible());
    BossHealthSummary boss;
    for (const auto& monster : _monsterPool)
    {
        if (monster.active && monster.state != MonsterState::Dead && monster.type == MonsterType::Boss)
        {
            ++boss.count;
            boss.current += std::max(0.0f, monster.hp);
            boss.maximum += monster.maxHp;
        }
    }
    _combatHud.refresh(battleVisible, _wallHP, _wallMaxHP, boss);
}

void MainScene::openBattleSettings()
{
    if (_gameState != GameState::update) return;
    stopContinuousFire();
    _aimDragging = false;
    _aimingSkill = -1;
    _skillHud.hideIndicator();
    _battleSettings.setHomeName(_mode->homeName);
    _battleSettings.show();
    _gameState = GameState::pause;
    AXLOGI("[Battle] settings opened: mode={}", _mode->id);
}

void MainScene::closeBattleSettings()
{
    _battleSettings.hide();
    _gameState = GameState::update;
    AXLOGI("[Battle] settings closed: mode={}", _mode->id);
}

// 放弃本局回到本玩法的主页。三种玩法走同一条路：先收尾战场，再按档案里的“主页”去处。
// 闯关主页是主城，镜头从城墙向城内平移；核心回开发入口，无尽回无尽主页。
void MainScene::returnHome()
{
    stopContinuousFire();
    _aimDragging = false;
    _aimingSkill = -1;
    _skillHud.hideIndicator();
    _battleSettings.hide();
    clearLevelModifiers();
    GameData::getInstance().abandonRun();
    refreshEconomyHUD();
    if (_mode->home == HomeKind::CampaignCity)
        showCampaignMenu(true);
    else
        showCurrentModeMenu();
    AXLOGI("[Battle] run abandoned: mode={}, home={}", _mode->id, _mode->homeName);
}

#if CG_DEBUG_TOOLS
// ImGui 跟随场景生命周期常驻，正式构建由 CG_DEBUG_TOOLS 整块剔除。
void MainScene::onEnter()
{
    Scene::onEnter();
    syncSandboxDraft();
    static bool s_fontLoaded = false;
    if (!s_fontLoaded)
    {
        ImGuiPresenter::getInstance()->addFont("fonts/NotoSansSC-Regular.ttf", 20.0f);
        s_fontLoaded = true;
    }
    ImGuiPresenter::getInstance()->addRenderLoop("#devtools",
                                                 AX_CALLBACK_0(MainScene::onImGuiDraw, this), this);
}

void MainScene::onExit()
{
    ImGuiPresenter::getInstance()->removeRenderLoop("#devtools");
    Scene::onExit();
}

void MainScene::onImGuiDraw()
{
    const ImVec2 viewport = ImGui::GetIO().DisplaySize;
    const ImVec2 initialSize(std::min(460.0f, viewport.x - 32.0f),
                             std::min(350.0f, viewport.y - 32.0f));
    ImGui::SetNextWindowPos(ImVec2(viewport.x - initialSize.x - 16.0f,
                                   viewport.y - initialSize.y - 16.0f),
                            ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(initialSize, ImGuiCond_FirstUseEver);
    const bool upgradeOpen = _upgradePanel && _upgradePanel->isVisible();
    if (upgradeOpen != _debugPanelParked)
    {
        ImGui::SetNextWindowCollapsed(upgradeOpen, ImGuiCond_Always);
        const ImVec2 position = upgradeOpen
            ? ImVec2(viewport.x - initialSize.x - 16.0f, viewport.y - 42.0f)
            : ImVec2(_debugPanelSavedPos.x, _debugPanelSavedPos.y);
        ImGui::SetNextWindowPos(position, ImGuiCond_Always);
        _debugPanelParked = upgradeOpen;
    }
    if (!ImGui::Begin("开发者工具"))
    {
        ImGui::End();
        return;
    }
    if (!upgradeOpen)
    {
        const ImVec2 position = ImGui::GetWindowPos();
        _debugPanelSavedPos = Vec2(position.x, position.y);
    }
    ImGui::Text("帧率: %.1f", 1.0f / ImGui::GetIO().DeltaTime);
    // 上一帧的绘制调用与顶点数：衡量 DrawNode 改精灵、静态部件合批的收益（取自渲染器计数）
    ImGui::Text("绘制批次: %d  顶点: %d", static_cast<int>(_director->getRenderer()->getDrawnBatches()),
                static_cast<int>(_director->getRenderer()->getDrawnVertices()));
    ImGui::BeginDisabled(!planner_workbench::supported());
    if (ImGui::Button("打开策划配置工作台"))
        _plannerWorkbenchMessage = planner_workbench::open();
    ImGui::EndDisabled();
    if (!planner_workbench::supported())
        ImGui::TextDisabled("此入口仅用于macOS桌面版。");
    if (!_plannerWorkbenchMessage.empty())
        ImGui::TextWrapped("%s", _plannerWorkbenchMessage.c_str());
    if (ImGui::BeginTabBar("开发者工具标签"))
    {
        if (ImGui::BeginTabItem("开发模式控制"))
        {
            drawDevelopmentControlTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("展台"))
        {
            _showcase.draw();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("实时调参"))
        {
            drawTuningTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("怪物参数"))
        {
            drawMonsterTuningTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("沙盒"))
        {
            drawSandboxTab();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
}

void MainScene::drawDevelopmentControlTab()
{
    if (ImGui::Button("返回开发入口"))
    {
        AXLOGI("[DevelopmentControl] return to development menu");
        showDevelopmentMenu();
    }

    const bool inBattle = _gameState == GameState::update || _gameState == GameState::pause;
    ImGui::BeginDisabled(!inBattle);

    ImGui::SeparatorText("战场辅助线");
    if (ImGui::Checkbox("车道线", &_showLaneLines) && _debugLaneLines)
        _debugLaneLines->setVisible(_showLaneLines);
    ImGui::BeginDisabled(_debugDepthLines == nullptr);
    if (ImGui::Checkbox("纵深线", &_showDepthLines) && _debugDepthLines)
        _debugDepthLines->setVisible(_showDepthLines);
    ImGui::EndDisabled();
    if (ImGui::Checkbox("出怪线", &_showSpawnLine) && _debugSpawnLine)
        _debugSpawnLine->setVisible(_showSpawnLine);

    ImGui::SeparatorText("本局控制");
    ImGui::EndDisabled();
    ImGui::BeginDisabled(!inBattle && _gameState != GameState::end);
    if (ImGui::Button("重开本局"))
    {
        stopContinuousFire();
        AXLOGI("[DevelopmentControl] restart");
        restartRun();
    }
    ImGui::BeginDisabled(!inBattle || _waveDirector.waves().empty());
    if (ImGui::Button("上一波"))
    {
        stopContinuousFire();
        AXLOGI("[DevelopmentControl] wave offset=-1");
        gotoWave(-1);
    }
    ImGui::SameLine();
    if (ImGui::Button("下一波"))
    {
        stopContinuousFire();
        AXLOGI("[DevelopmentControl] wave offset=1");
        gotoWave(1);
    }
    ImGui::SameLine();
    if (ImGui::Button("跳到末波"))
    {
        stopContinuousFire();
        AXLOGI("[DevelopmentControl] wave offset=last");
        gotoWave(static_cast<int>(_waveDirector.waves().size()));
    }
    ImGui::EndDisabled();
    ImGui::EndDisabled();
}

void MainScene::drawTuningTab()
{
    ImGui::SeparatorText("射箭");
    // 允许归零：箭从弓上脱离后停在发射点，便于逐帧检查单箭/多重箭表现。
    ImGui::SliderFloat("箭矢速度", &_archer.tuning().arrowSpeed, 0.0f, 2000.0f, "%.0f 像素/秒");
    if (_mode->fireRate == FireRateSource::Campaign)
    {
        ImGui::SliderFloat("闯关基础射击间隔", &_archer.tuning().campaignFireInterval,
                           0.05f, 2.0f, "%.2f 秒/发");
    }
    else
    {
        ImGui::SliderFloat("快速模式基础射击间隔", &_archer.tuning().fastFireInterval, 0.05f, 2.0f,
                           "%.2f 秒/发");
    }
    ImGui::Text("疾射升级后实际间隔: %.3f 秒/发", currentCombatStats().fireInterval);
    // 进阶参数：玩法实验性质，默认收起——抛物线弹道会显著改变瞄准手感，
    // 属于"丰富玩法"的候选（比如后续做成可解锁的箭塔改造）
    if (ImGui::CollapsingHeader("进阶参数（玩法实验）"))
    {
        ImGui::SliderFloat("抛物线重力", &_archer.tuning().arrowGravity,
                           0.0f, 900.0f, "%.0f（0=直线弹道）");
    }
    ImGui::SeparatorText("技能（M1）");
    ImGui::SliderFloat("回蓝速度", &SkillResources::regenPerSecond(),
                       0.0f, 20.0f, "%.1f 点/秒");
    ImGui::SliderFloat("火球半径", &FIREBALL_RADIUS, 40.0f, 200.0f, "%.0f 像素");
    ImGui::SliderFloat("冰冻强度", &FREEZE_SLOW, 0.05f, 1.0f, "%.2f（移速比例）");
    ImGui::SliderFloat("闪电麻痹概率", &LIGHTNING_STUN_CHANCE, 0.0f, 1.0f, "%.2f");
    ImGui::SeparatorText("战场状态");
    ImGui::Text("城墙血量: %d  击杀: %d  蓝量: %.0f", _wallHP,
                GameData::getInstance().economy().runKills(), _skillResources.mana());
}

void MainScene::drawMonsterTuningTab()
{
    static const char* monsterNames[] = {"普通怪", "快速怪", "远程怪", "护盾怪", "自爆怪",
                                         "飞行怪", "治疗怪", "分裂怪", "狂暴怪", "幽灵怪",
                                         "召唤怪", "护符怪", "Boss"};
    static const char* powerLabels[] = {"啃墙伤害", "啃墙伤害", "弹丸伤害", "啃墙伤害", "自爆伤害",
                                        "弹丸伤害", "治疗量", "啃墙伤害", "啃墙伤害", "啃墙伤害",
                                        "召唤数量", "啃墙伤害", "单发伤害"};

    ImGui::SeparatorText("全局");
    float baseSpeed = _monsterBalance.baseSpeed();
    if (ImGui::SliderFloat("基础速度", &baseSpeed, 10.0f, 300.0f, "%.0f 像素/秒"))
    {
        _monsterBalance.setBaseSpeed(baseSpeed);
        _monsterTuningDirtyType = _monsterTuningType;
    }
    float baseBodyRadius = _monsterBalance.baseBodyRadius();
    if (ImGui::SliderFloat("基础体型", &baseBodyRadius, 8.0f, 24.0f, "%.0f 像素半径"))
    {
        _monsterBalance.setBaseBodyRadius(baseBodyRadius);
        _monsterTuningDirtyType = _monsterTuningType;
    }

    ImGui::SeparatorText("类型参数");
    ImGui::Combo("怪物类型", &_monsterTuningType, monsterNames,
                 static_cast<int>(MonsterBalance::TYPE_COUNT));
    const auto type = static_cast<MonsterType>(_monsterTuningType);
    auto value      = _monsterBalance.parameters(type);
    bool changed    = false;
    if (_mode->waveSource == WaveSource::CampaignLevel)
    {
        float campaignHp = value.campaignMaxHp.value_or(value.maxHp * GameData::getInstance().enemyHealthMultiplier());
        if (ImGui::DragFloat("闯关默认生命", &campaignHp, 1.0f, 1.0f, 99999.0f, "%.1f"))
        {
            value.campaignMaxHp = campaignHp;
            changed = true;
        }
    }
    else
    {
        changed |= ImGui::SliderFloat("生命上限", &value.maxHp, 1.0f, 100.0f, "%.1f");
    }
    changed |= ImGui::SliderInt("金币掉落", &value.coinDrop, 1, 20);
    changed |= ImGui::SliderFloat("速度倍率", &value.speedMultiplier, 0.1f, 4.0f, "%.2f 倍");
    changed |= ImGui::SliderFloat("体型倍率", &value.bodyScale, 0.4f, 3.0f, "%.2f 倍");
    changed |= ImGui::SliderFloat("击退承受系数", &value.knockbackFactor, 0.0f, 2.0f, "%.2f 倍");
    changed |= ImGui::SliderInt(powerLabels[_monsterTuningType], &value.actionPower, 0, 50);
    if (type != MonsterType::Bomber)
    {
        changed |= ImGui::SliderFloat("行为间隔", &value.actionInterval, 0.1f, 10.0f, "%.2f 秒");
    }

    const bool usesStopRatio = type == MonsterType::Ranged || type == MonsterType::Flyer ||
                               type == MonsterType::Healer || type == MonsterType::Summoner ||
                               type == MonsterType::Boss;
    if (usesStopRatio)
    {
        changed |= ImGui::SliderFloat("驻足位置下限", &value.stopRatioMin, 0.05f, 0.90f, "%.2f 纵深");
        changed |= ImGui::SliderFloat("驻足位置上限", &value.stopRatioMax, 0.05f, 0.90f, "%.2f 纵深");
    }

    if (changed)
    {
        _monsterBalance.setParameters(type, value);
        _monsterTuningDirtyType = _monsterTuningType;
    }
    if (_monsterTuningDirtyType >= 0 && !ImGui::IsAnyItemActive())
    {
        const auto loggedType  = static_cast<MonsterType>(_monsterTuningDirtyType);
        const auto& loggedData = _monsterBalance.parameters(loggedType);
        AXLOGI("[CampaignBalance][MonsterTuning] updated: type={}, baseSpeed={}, baseBodyRadius={}, hp={}, coins={}, speedMul={}, "
               "bodyScale={}, knockbackFactor={}, power={}, interval={}, stop=[{},{}]",
               monsterNames[_monsterTuningDirtyType], _monsterBalance.baseSpeed(),
               _monsterBalance.baseBodyRadius(), loggedData.maxHp, loggedData.coinDrop,
               loggedData.speedMultiplier,
               loggedData.bodyScale, loggedData.knockbackFactor, loggedData.actionPower,
               loggedData.actionInterval,
               loggedData.stopRatioMin, loggedData.stopRatioMax);
        _monsterTuningDirtyType = -1;
    }

    ImGui::TextDisabled("生效范围：之后生成的怪物");
    if (ImGui::Button("恢复当前怪物默认值"))
    {
        _monsterBalance.reset(type);
        _monsterTuningDirtyType = -1;
        AXLOGI("[MonsterTuning] reset type: {}", monsterNames[_monsterTuningType]);
    }
    ImGui::SameLine();
    if (ImGui::Button("全部恢复默认值"))
    {
        _monsterBalance.resetAll();
        _monsterTuningDirtyType = -1;
        AXLOGI("[MonsterTuning] reset all monster parameters");
    }
}

void MainScene::syncSandboxDraft()
{
    _sandboxDraft = GameData::getInstance().debugPlayerData();
}

void MainScene::sandboxKillAllMonsters()
{
    int killed = 0;
    // 分裂怪死亡会生成子体，多走一遍即可把同一批子体也纳入这次沙盒清场。
    for (int pass = 0; pass < 2; ++pass)
    {
        for (auto& monster : _monsterPool)
        {
            if (monster.active && monster.state != MonsterState::Dead)
            {
                killMonster(monster);
                ++killed;
            }
        }
    }
    _enemyBolts.clear();
    AXLOGI("[Sandbox] battlefield cleared: killed={}, enemyBoltsRecycled=true", killed);
}

void MainScene::sandboxOpenUpgradePreview()
{
    if (_settlementView.isVisible())
    {
        return;
    }
    stopContinuousFire();
    _gameState         = GameState::end;
    _settlementView.blockForPreview();
    _upgradePanel->open();
    AXLOGI("[Sandbox] upgrade preview opened without settlement");
}

void MainScene::drawSandboxTab()
{
    auto& data = GameData::getInstance();

    ImGui::SeparatorText("当前局作弊");
    if (ImGui::Checkbox("城墙无敌", &_sandboxInvincibleWall))
    {
        AXLOGI("[Sandbox] invincible wall={}", _sandboxInvincibleWall);
    }
    if (ImGui::Checkbox("无限蓝量", &_sandboxInfiniteMana))
    {
        AXLOGI("[Sandbox] infinite mana={}", _sandboxInfiniteMana);
    }
    if (ImGui::Checkbox("技能无冷却", &_sandboxNoSkillCooldown))
    {
        AXLOGI("[Sandbox] no skill cooldown={}", _sandboxNoSkillCooldown);
    }
    if (ImGui::Checkbox("射箭无冷却", &_sandboxNoFireCooldown))
    {
        AXLOGI("[Sandbox] no fire cooldown={}", _sandboxNoFireCooldown);
    }

    const bool runControllable = data.economy().runActive() && !_settlementView.isVisible();
    ImGui::Text("当前模式: %s", _mode->displayName);
    switch (_mode->waveSource)
    {
    case WaveSource::CoreBaseline:
        ImGui::Text("核心波次: %d / %d", static_cast<int>(_waveDirector.index()) + 1,
                    static_cast<int>(_waveDirector.waves().size()));
        break;
    case WaveSource::EndlessGenerated:
        ImGui::Text("当前波次: %d", _endlessWaveNumber);
        break;
    case WaveSource::CampaignLevel:
        ImGui::Text("当前关卡: %d", static_cast<int>(_levelIndex) + 1);
        break;
    }
    ImGui::BeginDisabled(_mode->waveSource != WaveSource::CampaignLevel);
    if (ImGui::Button("上一关"))
    {
        sandboxGotoLevel(-1);
    }
    ImGui::SameLine();
    if (ImGui::Button("下一关"))
    {
        sandboxGotoLevel(1);
    }
    ImGui::EndDisabled();

    ImGui::BeginDisabled(!runControllable);
    if (ImGui::Button("立即获胜并结算"))
    {
        AXLOGI("[Sandbox] forced clear: mode={}", _mode->id);
        if (_mode->clearOutcome == WaveClearOutcome::EndlessAdvance)
        {
            offerRunBuff();
        }
        else
        {
            showSettlement(true);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("立即失败并结算"))
    {
        _wallHP = 0;
        AXLOGI("[Sandbox] forced defeat");
        showSettlement(false);
    }
    if (ImGui::Button("秒杀场上全部敌人"))
    {
        sandboxKillAllMonsters();
    }
    ImGui::SameLine();
    if (ImGui::Button("回满城墙"))
    {
        _wallMaxHP = data.wallMaxHealth();
        _wallHP    = _wallMaxHP;
        AXLOGI("[Sandbox] wall restored: hp={}", _wallHP);
    }
    ImGui::SameLine();
    if (ImGui::Button("补满蓝量"))
    {
        _skillResources.fillMana();
        AXLOGI("[Sandbox] mana restored");
    }
    ImGui::EndDisabled();

    if (ImGui::Button("预览升级页"))
    {
        sandboxOpenUpgradePreview();
    }

    ImGui::SeparatorText("持久化玩家数据");
    ImGui::TextDisabled("修改草稿后点击“应用到存档”，桌面与微信存档都会立即写入。");
    ImGui::InputInt("金币", &_sandboxDraft.coins, 100, 1000);
    ImGui::InputInt("水晶", &_sandboxDraft.crystals, 10, 100);
    ImGui::InputInt("已通关关数", &_sandboxDraft.highestClearedStage, 1, 1);
    ImGui::InputInt("已领奖关数", &_sandboxDraft.highestRewardedStage, 1, 1);
    ImGui::InputInt("城墙补给库存", &_sandboxDraft.wallKitStock, 1, 5);
    ImGui::InputInt("法力符文库存", &_sandboxDraft.manaCharmStock, 1, 5);
    ImGui::TextDisabled("关卡进度在重开或开始下一局时生效。");

    for (size_t i = 0; i < _sandboxDraft.upgradeLevels.size(); ++i)
    {
        const auto id      = static_cast<UpgradeId>(i);
        const auto& definition = data.upgradeDefinition(id);
        const std::string label = definition.name + "进度##" + definition.key;
        if (definition.isInfinite()) ImGui::InputInt(label.c_str(), &_sandboxDraft.upgradeLevels[i]);
        else ImGui::SliderInt(label.c_str(), &_sandboxDraft.upgradeLevels[i], 0, definition.maxLevel());
    }

    const char* skillNames[] = {"解锁火球", "解锁冰冻", "解锁箭雨", "解锁闪电"};
    for (size_t i = 0; i < _sandboxDraft.skillUnlocked.size(); ++i)
    {
        ImGui::Checkbox(skillNames[i], &_sandboxDraft.skillUnlocked[i]);
    }

    if (ImGui::Button("填充常用测试值"))
    {
        _sandboxDraft.coins    = 999999;
        _sandboxDraft.crystals = 999999;
        _sandboxDraft.highestClearedStage =
            std::max(0, static_cast<int>(CampaignCatalog::shared().campaign().levels().size()) - 1);
        _sandboxDraft.highestRewardedStage = _sandboxDraft.highestClearedStage;
        for (size_t i = 0; i < _sandboxDraft.upgradeLevels.size(); ++i)
        {
            _sandboxDraft.upgradeLevels[i] = data.upgradeDefinition(static_cast<UpgradeId>(i)).configuredLevels();
        }
        _sandboxDraft.skillUnlocked.fill(true);
    }
    ImGui::SameLine();
    if (ImGui::Button("重新读取存档"))
    {
        syncSandboxDraft();
    }
    if (ImGui::Button("应用到存档"))
    {
        _sandboxDraft.highestClearedStage =
            std::clamp(_sandboxDraft.highestClearedStage, 0,
                       static_cast<int>(CampaignCatalog::shared().campaign().levels().size()));
        _sandboxDraft.highestRewardedStage =
            std::clamp(_sandboxDraft.highestRewardedStage, 0,
                       _sandboxDraft.highestClearedStage);
        data.debugApplyPlayerData(_sandboxDraft);
        syncSandboxDraft();
        refreshCampaignFacilities();
        _wallMaxHP = data.wallMaxHealth();
        _wallHP = std::min(_wallHP, _wallMaxHP);
        refreshEconomyHUD();
        refreshSkillHUD();
    }
    ImGui::SameLine();
    if (ImGui::Button("恢复初始存档..."))
    {
        ImGui::OpenPopup("确认恢复初始存档");
    }

    if (ImGui::BeginPopupModal("确认恢复初始存档", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text("金币、水晶、关卡进度、补给和全部升级会恢复初始值。\n本局临时击杀收益不受影响。");
        if (ImGui::Button("确认恢复"))
        {
            data.debugResetPlayerData();
            syncSandboxDraft();
            refreshCampaignFacilities();
            _wallMaxHP = data.wallMaxHealth();
            _wallHP = std::min(_wallHP, _wallMaxHP);
            refreshEconomyHUD();
            refreshSkillHUD();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("取消"))
        {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}
#endif  // CG_DEBUG_TOOLS（调试层整块结束）

PlayerCombatStats MainScene::currentCombatStats() const
{
    const auto& data = GameData::getInstance();
    PlayerCombatStats base;
    base.arrowDamage = data.arrowDamage();
    const auto& tuning = _archer.tuning();
    const float modeFireInterval = _mode->fireRate == FireRateSource::Campaign
                                       ? tuning.campaignFireInterval : tuning.fastFireInterval;
    base.fireInterval = modeFireInterval * data.fireIntervalMultiplier();
    base.multiShotCount = data.multiShotCount();
    base.knockbackDistance = data.knockbackDistance();
    base.criticalChance = data.criticalChance();
    base.multiShotDamage = data.attributeValue("multi_shot_damage");
    base.poisonSlow = data.attributeValue("poison_attack_slow");
    base.poisonDuration = data.attributeValue("poison_duration");
    if (_rule == BattleRule::Headwind) base.arrowSpeedScale = _modifiers.headwind().arrowSpeedScale;
    return _mode->appliesRunBuffs ? _runBuffs.resolve(base) : base;
}

void MainScene::beginContinuousFire(ax::Touch* touch)
{
    if (!touch || _gameState != GameState::update ||
        !_continuousFire.begin(touch->getID(), touch->getLocation()))
    {
        return;
    }
    _archer.fireAt(_continuousFire.target(), currentCombatStats());
}

void MainScene::stopContinuousFire(int touchId)
{
    _continuousFire.stop(touchId);
}

// ---------------------------------------------------------------------------
// 击杀统一入口：箭矢命中和技能 AOE 都走这里。进 Dead 状态而非直接回收——
// 回池动作由 updateMonsters 统一做（遍历中不改池状态，更安全）
// ---------------------------------------------------------------------------
void MainScene::killMonster(Monster& m)
{
    if (m.state == MonsterState::Dead)
    {
        return;
    }
    m.state = MonsterState::Dead;
    auto& data = GameData::getInstance();
    const int coinsBefore = data.economy().runCoins();
    if (data.recordKill(m.coinDrop))
    {
        const int earned = data.economy().runCoins() - coinsBefore;
        if (earned > 0)
            _coinPickups.spawn(m.node->getPosition() + Vec2(0.0f, m.bodyR + 14.0f), earned);
    }
    refreshEconomyHUD();
    // 分裂怪：死亡时在原地裂出两只小快怪。注意这对不同伤害的克制关系——
    // 单点箭：杀一只变两只（分裂怪的血条优势）；AOE 技能：子体出生在
    // 爆炸半径内，同一帧的后续判定直接带走（AOE 一锅端）——一石二鸟的设计
    if (m.type == MonsterType::Splitter)
    {
        const Vec2 c = m.node->getPosition();
        spawnMinion(MonsterType::Fast, c + Vec2(-SPLIT_CHILD_OFFSET, 0));
        spawnMinion(MonsterType::Fast, c + Vec2(SPLIT_CHILD_OFFSET, 0));
    }
}

// 扣血统一入口：箭、火球、闪电都走这里。扣血与击杀分离，加新怪时不用再动伤害逻辑
bool MainScene::damageMonster(Monster& m, int dmg, DamageKind kind)
{
    if (!m.active || m.state == MonsterState::Dead || dmg <= 0 || (kind != DamageKind::Reflected && _wallHP <= 0))
    {
        return false;
    }
    // 护符怪的一次性全能护盾：挡【任何】伤害（箭和技能都挡）。挡下后重画皮，
    // 金环消失——"盾破了"必须有即时视觉反馈，玩家才知道下一击能杀
    if (m.shieldCharges > 0)
    {
        m.shieldCharges--;
        _effects.spawn(0, m.node->getPosition() + Vec2(0, m.bodyR), m.bodyR + 10.0f, 0.2f);  // 碎盾闪光
        applyMonsterSkin(m);
        return false;
    }
    const auto result = resolveCombatDamage(m.hp, dmg, 0, m.abilities.reflection(), kind);
    m.hp = result.remainingHealth;
    if (result.applied > 0) m.sinceDamage = 0.0f;  // 再生：受伤后重新计时
    if (m.hp <= 0)
    {
        killMonster(m);
    }
    if (result.reflected > 0)
    {
        AXLOGD("[Progression][DamageReflection] monster={} received={}, returned to wall={}", m.instanceId, result.applied, result.reflected);
        damageWall(result.reflected, 0, DamageKind::Reflected);
    }
    return result.applied > 0;
}

MainScene::Monster* MainScene::livingMonster(MonsterInstanceId id)
{
    if (!id) return nullptr;
    for (auto& monster : _monsterPool)
        if (monster.instanceId == id && monster.active && monster.state != MonsterState::Dead) return &monster;
    return nullptr;
}

void MainScene::applyKnockback(Monster& m, float sourceDistance)
{
    if (m.state == MonsterState::Dead)
    {
        return;
    }
    const float distance = std::max(0.0f, sourceDistance) * m.knockbackFactor;
    Vec2 away = m.node->getPosition() - m.targetPos;
    if (distance <= 0.0f || away.lengthSquared() < 1.0f)
    {
        return;
    }
    away.normalize();
    m.knockbackDirection = away;
    m.knockbackRemaining = std::min(MAX_QUEUED_KNOCKBACK,
                                    m.knockbackRemaining + distance);
}

bool MainScene::hitMonsterWithArrow(const PlayerArcher::ArrowHit& arrow)
{
    for (auto& monster : _monsterPool)
    {
        if (!monster.active || monster.state == MonsterState::Dead ||
            (monster.type == MonsterType::Ghost && monster.ghostHidden))
            continue;

        const float hitRadius = monster.bodyR + 6.0f;
        const Vec2 center = monster.node->getPosition() + Vec2(0, monster.bodyR);
        if ((arrow.position - center).lengthSquared() >= hitRadius * hitRadius)
            continue;

        if (monster.type == MonsterType::Shield)
            _effects.spawn(0, center, monster.bodyR + 8.0f, 0.18f);
        else if (damageMonster(monster, arrow.damage) && monster.state != MonsterState::Dead)
        {
            applyKnockback(monster, arrow.knockbackDistance);
            monster.researchStatus.poison(arrow.poisonSlow, arrow.poisonDuration);
        }
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// 车道几何：统一数据模型的核心——怪物只关心"我在哪条车道、推进到哪"，
// 车道的世界坐标由当前布局换算，呈现层（两种视角）差异全部关在这三个函数里
// ---------------------------------------------------------------------------
int MainScene::laneCount() const
{
    return LANE_COUNT;
}

ax::Vec2 MainScene::laneSpawnPos(int lane) const
{
    auto vs = _director->getVisibleSize();
    auto o  = _director->getVisibleOrigin();
    float laneW = vs.width / LANE_COUNT;
    return Vec2(o.x + laneW * (lane + 0.5f), o.y + vs.height * SPAWN_RATIO);
}

ax::Vec2 MainScene::laneWallPos(int lane) const
{
    auto vs = _director->getVisibleSize();
    auto o  = _director->getVisibleOrigin();
    float laneW = vs.width / LANE_COUNT;
    return Vec2(o.x + laneW * (lane + 0.5f), obliqueWallTop(o, vs));
}

// 飞行怪游荡航点：在"远区空域"里随机取点——城墙与出怪线之间的整块矩形。
ax::Vec2 MainScene::pickFlyerWaypoint() const
{
    auto vs = _director->getVisibleSize();
    auto o  = _director->getVisibleOrigin();
    const float r1 = static_cast<float>(rand()) / RAND_MAX;
    const float r2 = static_cast<float>(rand()) / RAND_MAX;
    const float y0 = obliqueWallTop(o, vs) + vs.height * 0.10f;  // 不贴城墙
    const float y1 = o.y + vs.height * (SPAWN_RATIO - 0.06f);   // 不出出怪线
    return Vec2(o.x + 50.0f + r1 * (vs.width - 100.0f), y0 + r2 * (y1 - y0));
}

// ---------------------------------------------------------------------------
// 怪物对象池：与箭矢池同一个思想——开局一次建好，出怪=激活，死亡=隐藏归池
// ---------------------------------------------------------------------------
void MainScene::initMonsterPool()
{
    _monsterPool.reserve(MONSTER_POOL_SIZE);
    for (int i = 0; i < MONSTER_POOL_SIZE; ++i)
    {
        Monster m;
        m.node = IconView::create();  // 空壳：外观推迟到出生时按类型选帧（槽位与外观分离）
        m.node->setVisible(false);
        _battleRoot->addChild(m.node, 2);  // zOrder 2：战场之上、箭矢（3）之下
        // 三个状态标记都是怪物节点的子精灵，状态持续期间才显示，位置与怪物同为脚底原点。
        // 冰冻：蓝色圆环；麻痹：黄色锯齿电纹（闪电技能的 stun 视觉）；蓄力：橙色光环（飞行怪攻击前摇的提示）。
        // 具体帧和大小在 setupMonster 里按体型设置。
        m.slowMark = IconView::create();
        m.slowMark->setVisible(false);
        m.node->addChild(m.slowMark, 1);
        m.stunMark = IconView::create();
        m.stunMark->setVisible(false);
        m.node->addChild(m.stunMark, 1);
        m.windupMark = IconView::create();
        m.windupMark->setVisible(false);
        m.node->addChild(m.windupMark, 1);
        // 精英词缀标记和号令光环：出生时按词缀决定显隐。光环放在怪物身体下面，不遮挡身体。
        m.affixMark = IconView::create();
        m.affixMark->setVisible(false);
        m.node->addChild(m.affixMark, 2);
        m.commandAura = IconView::create();
        m.commandAura->setVisible(false);
        m.node->addChild(m.commandAura, -1);
        _monsterPool.push_back(m);
    }
    AXLOGI("[MonsterBreath] initialized: pool={}, scaleX={}, scaleY={}, speed=[{},{}]",
           MONSTER_POOL_SIZE, MONSTER_BREATH_SCALE_X, MONSTER_BREATH_SCALE_Y,
           MONSTER_BREATH_SPEED_MIN, MONSTER_BREATH_SPEED_MAX);
}

// 按类型选皮。读图识怪原则：每种怪都有专属的"零件"（盾环/引信/翅膀/十字…），
// 玩家不用记颜色，看零件就知道威胁类型和应对方式。图形原稿在 Battle/BattleArt::drawMonster，
// 开发版导出器把它烘焙成图集帧；这里只选帧并按体型缩放。
// 护符怪带金环的那一帧只在 shieldCharges>0 时用，破盾后再调一次本函数就换成无环帧。
void MainScene::applyMonsterSkin(Monster& m)
{
    const bool shielded = m.type == MonsterType::Aegis && m.shieldCharges > 0;
    m.node->show(BattleFrames::monster(m.type, shielded), m.bodyR);
}

// 出生点按出生方向算：spawn=出怪线（默认）；left/right=侧翼，从屏外滑入
ax::Vec2 MainScene::groupSpawnPos(const std::string& from, int lane) const
{
    if (from == "left" || from == "right")
    {
        auto vs = _director->getVisibleSize();
        auto o  = _director->getVisibleOrigin();
        const float wallTop = obliqueWallTop(o, vs);
        const float spawnY  = o.y + vs.height * SPAWN_RATIO;
        const float r1      = static_cast<float>(rand()) / RAND_MAX;
        // 战场中段高度随机一点，避免侧翼怪排队从同一个高度进来
        const float y = wallTop + 60.0f + r1 * (spawnY - wallTop - 120.0f);
        const float x = from == "left" ? o.x - 20.0f : o.x + vs.width + 20.0f;
        return Vec2(x, y);
    }
    return laneSpawnPos(lane);  // 默认：出怪线
}

// 从池里找一个空槽位。对象池的核心操作：分配 = 翻标志位，不做内存分配
// （返回类型要写全 MainScene::Monster——类外定义成员函数时，
//   返回类型的名字查找发生在类的作用域之外，这是 C++ 的经典坑）
MainScene::Monster* MainScene::allocMonster()
{
    for (auto& m : _monsterPool)
    {
        if (!m.active)
        {
            return &m;
        }
    }
    return nullptr;
}

// 战中生怪：分裂怪的子体、召唤怪的召唤物。和波次出怪的唯一区别是
// 出生点由调用方指定（父怪死亡位置/召唤者身边），目标点直指城墙
void MainScene::spawnMinion(MonsterType type, const Vec2& pos)
{
    Monster* m = allocMonster();
    if (!m)
    {
        return;  // 池满就生不出来——池容量天然就是"召唤通胀"的刹车
    }
    m->lane = laneCount() > 1 ? rand() % laneCount() : 0;
    setupMonster(*m, type, pos, laneWallPos(m->lane));
}

// 槽位初始化：状态复位 + 类型数值表 + 画皮。spawnMonster（波次出怪）和
// spawnMinion（战中生怪）共用这一套，差异只在"出生点/目标点怎么算"
void MainScene::setupMonster(Monster& m, MonsterType type, const Vec2& spawnPos, const Vec2& targetPos,
                             float configuredSpeed, EliteAffix affix)
{
    if (type == MonsterType::Boss) affix = EliteAffix::None;  // Boss 用独立的阶段规则，不套词缀
    m.active        = true;
    m.instanceId    = ++_nextMonsterInstanceId;
    m.state         = MonsterState::Walk;
    m.attackTimer   = 0.0f;
    m.slowTimer     = 0.0f;   // 技能状态复位（池化复用，上一局的减速/麻痹不能带过来）
    m.stunTimer     = 0.0f;
    m.researchStatus.reset();
    m.knockbackDirection = Vec2::ZERO;
    m.knockbackRemaining = 0.0f;
    m.windupTimer   = 0.0f;   // 攻击前摇复位（飞行怪/Boss）
    m.hp            = 1.0f;
    m.shieldCharges = 0;      // 一次性护盾复位（护符怪在类型表里给 1 层）
    m.ghostHidden   = false;  // 幽灵状态复位
    m.ghostTimer    = GHOST_SHOW_TIME;
    m.type          = type;
    // 出生时固化当前数值：开发者工具调参只影响之后生成的怪物，场上对象不会突变。
    const auto* level = _mode->waveSource == WaveSource::CampaignLevel ? &currentLevel() : nullptr;
    const auto parameters = _monsterBalance.parametersForLevel(
        type, level, _researchBattle ? GameData::getInstance().enemyHealthMultiplier() : 1.0f);
    const float r2 = static_cast<float>(rand()) / RAND_MAX;  // 个体速度随机源
    const float breathPhaseSeed = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
    const float breathSpeedSeed = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
    const EliteModifiers elite = eliteModifiers(affix, _modifiers);  // 普通怪是全 1 的空修饰
    m.hp          = parameters.maxHp * elite.hpScale;
    m.knockbackFactor = parameters.knockbackFactor;
    m.maxHp       = m.hp;
    m.coinDrop    = parameters.coinDrop + elite.coinBonus;
    m.actionPower = parameters.actionPower;
    m.abilities   = parameters.abilities;
    m.speed       = _monsterBalance.spawnSpeed(parameters, r2, configuredSpeed) * elite.speedScale;
    m.bodyR       = _monsterBalance.baseBodyRadius() * parameters.bodyScale * elite.bodyScale;
    m.breathPhase = breathPhaseSeed * 6.2831853f;
    m.breathSpeed = MONSTER_BREATH_SPEED_MIN +
                    breathSpeedSeed * (MONSTER_BREATH_SPEED_MAX - MONSTER_BREATH_SPEED_MIN);
    m.node->setScale(1.0f);  // 对象池复用时清掉上一只怪停留的呼吸缩放
    if (type == MonsterType::Aegis)
    {
        m.shieldCharges = 1;
    }
    // 状态标记按体型缩放；show 会顺手把节点设为可见，所以紧跟着隐藏，之后由 updateMonsters 按状态显隐
    m.slowMark->show(BattleFrames::MARK_SLOW, m.bodyR);
    m.slowMark->setVisible(false);
    m.stunMark->show(BattleFrames::MARK_STUN, m.bodyR);
    m.stunMark->setVisible(false);
    m.windupMark->show(BattleFrames::MARK_WINDUP, m.bodyR);
    m.windupMark->setVisible(false);
    // 开火距离与攻击间隔：近战贴墙啃；远程/治疗/召唤按战场纵深比例停在各自的
    // 功能位（比例而非写死像素，横竖屏都成立）；飞行怪/Boss 进场后开始游荡
    const auto visibleSize = _director->getVisibleSize();
    const auto origin = _director->getVisibleOrigin();
    const float fieldDepth = origin.y + visibleSize.height * SPAWN_RATIO -
                             obliqueWallTop(origin, visibleSize);
    if (parameters.stopRatioMax > 0.0f)
    {
        const float t = static_cast<float>(rand()) / RAND_MAX;
        const float stopRatio = parameters.stopRatioMin +
                                t * (parameters.stopRatioMax - parameters.stopRatioMin);
        m.attackRange = fieldDepth * stopRatio;
    }
    else
    {
        m.attackRange = 6.0f;
    }
    m.attackInterval = parameters.actionInterval * elite.intervalScale;
    m.targetPos = targetPos;
    if (type == MonsterType::Flyer || type == MonsterType::Boss)
    {
        m.wanderTarget = pickFlyerWaypoint();  // 进场后的第一个游荡航点
        // 相位随机错开，避免所有飞行怪整齐划一地摆（集体同频摆动看着很假）
        m.wanderPhase  = static_cast<float>(rand()) / RAND_MAX * 6.2832f;
    }
    m.node->setOpacity(255);  // 幽灵怪隐身降过透明度，槽位复用时要复位
    m.node->setPosition(spawnPos);
    setupElite(m, affix);
    applyMonsterSkin(m);
    m.node->setVisible(true);
    if (type == MonsterType::Boss)
    {
        AXLOGI("[Campaign][CombatCore] boss spawned: hp={}, knockbackFactor={}", m.maxHp,
               parameters.knockbackFactor);
    }
}

void MainScene::spawnMonster(MonsterType type, int lane, const std::string& from, bool aligned,
                             float configuredSpeed, EliteAffix affix)
{
    Monster* m = allocMonster();
    if (!m)
    {
        AXLOGD("怪物池已满（{} 只在场），本次出怪丢弃", MONSTER_POOL_SIZE);
        return;
    }
    m->lane = lane >= 0 ? lane % laneCount() : (laneCount() > 1 ? rand() % laneCount() : 0);
    // 怪群感关键：同车道内横向抖动 + 个体速度差异。
    // 抖动对出生点和终点施加同一份偏移，怪物沿"平移后的车道"走直线，
    // 不会在半途被拉回车道中心线；侧翼滑入的不抖，保持轨迹干净
    const float r1 = static_cast<float>(rand()) / RAND_MAX;  // 0~1
    Vec2 jitter;
    if (from == "spawn" && !aligned)
    {
        const float laneW = _director->getVisibleSize().width / LANE_COUNT;
        jitter = Vec2((r1 - 0.5f) * laneW * 0.56f, 0);  // 行进方向垂直 → 左右散开
    }
    setupMonster(*m, type, groupSpawnPos(from, m->lane) + jitter, laneWallPos(m->lane) + jitter,
                 configuredSpeed, affix);
}

// ---------------------------------------------------------------------------
// 闯关配置：CampaignConfig 负责结构与校验，场景只持有当前关的波次运行时。
// 状态机：Idle → Spawning（按组出怪）→ Resting（清场休整）→ 下一波 → AllClear。
// ---------------------------------------------------------------------------
const LevelConfig& MainScene::currentLevel() const
{
    return CampaignCatalog::shared().campaign().levels()[_levelIndex];
}

void MainScene::activateLevel(size_t index, bool announceUnlocks)
{
    _levelIndex = std::min(index, CampaignCatalog::shared().campaign().levels().size() - 1);
    refreshWallPlaque();
    _waveDirector.setWaves(currentLevel().waves);

    auto unlocked = GameData::getInstance().beginStage(static_cast<int>(_levelIndex) + 1);
    refreshSkillHUD();
    if (announceUnlocks)
    {
        showSkillUnlocks(unlocked);
    }
    AXLOGI("[Campaign] level activated: stage={}, id={}, name={}, waves={}", _levelIndex + 1,
           currentLevel().id, currentLevel().name, _waveDirector.waves().size());
}

void MainScene::prepareEndlessWave(int waveNumber)
{
    std::vector<const WaveConfig*> templates;
    const auto& levels = CampaignCatalog::shared().campaign().levels();
    const size_t templateLevelCount = std::min<size_t>(5, levels.size());
    for (size_t i = 0; i < templateLevelCount; ++i)
    {
        for (const auto& wave : levels[i].waves)
        {
            templates.push_back(&wave);
        }
    }
    if (templates.empty())
    {
        _waveDirector.clear();
        return;
    }

    const int safeWave = std::max(1, waveNumber);
    const size_t templateIndex = static_cast<size_t>(safeWave - 1) % templates.size();
    const int cycle = (safeWave - 1) / static_cast<int>(templates.size());
    WaveConfig wave = *templates[templateIndex];
    wave.name = StringUtils::format("无尽第 %d 波", safeWave);
    wave.restAfter = 2.0f;
    const float intervalScale = std::pow(0.93f, static_cast<float>(cycle));
    for (auto& group : wave.groups)
    {
        group.count += cycle * std::max(1, group.count / 3);
        group.interval = std::max(0.18f, group.interval * intervalScale);
    }
    _waveDirector.setWaves({std::move(wave)});
    _endlessWaveNumber = safeWave;
    AXLOGI("[Wave][GameModes][Endless] wave prepared: wave={}, template={}, cycle={}", safeWave,
           templateIndex + 1, cycle);
}

void MainScene::advanceEndlessWave()
{
    prepareEndlessWave(_endlessWaveNumber + 1);
    _gameState = GameState::update;
}

void MainScene::showSkillUnlocks(const std::vector<SkillId>& skills)
{
    if (skills.empty())
    {
        return;
    }
    std::string names;
    for (const auto id : skills)
    {
        if (!names.empty()) names += "、";
        names += GameData::getInstance().skillDefinition(id).name;
    }
    _skillHud.showHint("新技能解锁：" + names + "！", 4.0f);
}

void MainScene::beginWave(size_t index)
{
    GameData::getInstance().checkpointRun();
    _waveDirector.begin(index, laneCount());
    if (_rule == BattleRule::Reinforce) spawnReinforcements(index);
    const auto& wave = _waveDirector.waves()[index];
    for (size_t i = 0; i < wave.groups.size(); ++i)
        if (wave.groups[i].useConfiguredSpeed)
            AXLOGI("[Wave][Campaign] configured group speed: stage={}, wave={}, group={}, speed={}, count={}",
                   _levelIndex + 1, index + 1, i + 1, wave.groups[i].configuredSpeed, wave.groups[i].count);
    switch (_mode->waveSource)
    {
    case WaveSource::EndlessGenerated:
        AXLOGI("[Wave][{}] wave started: wave={}, completed={}", _mode->logTag, _endlessWaveNumber,
               _endlessCompletedWaves);
        break;
    case WaveSource::CampaignLevel:
        AXLOGI("[Wave][{}] wave started: stage={}, wave={}/{}, name={}", _mode->logTag, _levelIndex + 1,
               index + 1, _waveDirector.waves().size(), wave.name);
        break;
    case WaveSource::CoreBaseline:
        AXLOGI("[Wave][{}] wave started: wave={}/{}, name={}", _mode->logTag, index + 1,
               _waveDirector.waves().size(), wave.name);
        break;
    }
}

void MainScene::updateWaves(float delta)
{
    if (_wallHP <= 0 || _waveDirector.waves().empty()) return;
    const bool cleared = _waveDirector.update(
        delta, laneCount(),
        [this](size_t index) { beginWave(index); },
        [this](const WaveDirector::Spawn& spawn) {
            std::string from = spawn.from;
            bool aligned = spawn.fixedLane;
            // 双翼夹击：出生线上的普通出怪每隔几只改走一翼，左右轮流；Boss 不参与。
            if (_rule == BattleRule::Flank && from == "spawn" && spawn.type != MonsterType::Boss)
            {
                const auto side = flankSide(_flankOrdinal++, _modifiers.flank().every);
                if (side != FlankSide::None)
                {
                    from = side == FlankSide::Left ? "left" : "right";
                    aligned = false;
                }
            }
            spawnMonster(spawn.type, spawn.lane, from, aligned, spawn.speed, spawn.affix);
        },
        [this]() {
            for (const auto& monster : _monsterPool)
                if (monster.active) return true;
            return false;
        });
    if (!cleared) return;
    if (_mode->clearOutcome == WaveClearOutcome::EndlessAdvance)
    {
        ++_endlessCompletedWaves;
        AXLOGI("[Wave][{}] wave cleared: wave={}, completed={}, kills={}", _mode->logTag,
               _endlessWaveNumber, _endlessCompletedWaves,
               GameData::getInstance().economy().runKills());
        if (_endlessCompletedWaves % 3 == 0) offerRunBuff();
        else advanceEndlessWave();
        return;
    }
    AXLOGI("[Wave][{}] all waves cleared: stage={}, waves={}, kills={}", _mode->logTag, _levelIndex + 1,
           _waveDirector.waves().size(), GameData::getInstance().economy().runKills());
    showSettlement(true);
}

// ---------------------------------------------------------------------------
// 怪物状态机驱动：Walk → 沿车道向城墙移动；Attack → 每秒啃一口扣墙血；
// Dead → 回收归池。状态机是游戏 AI 的入门结构：任何时刻怪物只在一个状态里，
// 每个状态只做自己的事，跳转条件写在状态内部，清晰不易乱。
// ---------------------------------------------------------------------------
void MainScene::updateMonsters(float delta)
{
    const auto visibleSize = _director->getVisibleSize();
    const auto origin = _director->getVisibleOrigin();
    updateEliteMonsters(delta);
    for (auto& m : _monsterPool)
    {
        if (!m.active)
        {
            continue;
        }
        if (m.state != MonsterState::Dead)
        {
            const int burnDamage = m.researchStatus.advance(delta);
            if (burnDamage > 0) damageMonster(m, burnDamage);
        }
        const DefenseTarget defenseTarget{m.instanceId, {}, (m.targetPos - m.node->getPosition()).length(),
            m.type != MonsterType::Flyer && m.type != MonsterType::Boss};
        const float researchMove = m.researchStatus.movementMultiplier() *
            (_researchBattle ? _castleDefense.movementMultiplier(defenseTarget) : 1);
        const float researchAttack = m.researchStatus.attackMultiplier();
        // 程序化呼吸：正弦曲线驱动轻微 squash-and-stretch。只改变绘制缩放，
        // m.bodyR 与圆形命中判定保持不变，因此这是纯表现动画。
        m.breathPhase += m.breathSpeed * delta;
        if (m.breathPhase >= 6.2831853f)
        {
            m.breathPhase -= 6.2831853f;
        }
        const float breath = sinf(m.breathPhase);
        m.node->setScale(1.0f - MONSTER_BREATH_SCALE_X * breath,
                         1.0f + MONSTER_BREATH_SCALE_Y * breath);
        // 冰冻减速（技能系统）：计时衰减 + 蓝环标记显隐
        if (m.slowTimer > 0.0f)
        {
            m.slowTimer -= delta;
        }
        if (m.slowMark)
        {
            m.slowMark->setVisible(m.slowTimer > 0.0f || m.researchStatus.frozen());
        }
        // 闪电麻痹：计时衰减 + 黄电纹显隐；麻痹=移速大降（15%）+ 不能攻击
        if (m.stunTimer > 0.0f)
        {
            m.stunTimer -= delta;
        }
        if (m.stunMark)
        {
            m.stunMark->setVisible(m.stunTimer > 0.0f || m.researchStatus.poisoned() || m.researchStatus.shocked());
        }
        // 攻击前摇标记（飞行怪）：橙环亮起 = "它要出手了"
        if (m.windupMark)
        {
            m.windupMark->setVisible(m.windupTimer > 0.0f);
        }
        // 击退是独立于 Walk/Attack 的短位移层：每帧先向远离城墙方向结算一小段，
        // 再让原状态机继续行动。这样不会瞬移，也不会额外制造一套 AI 状态。
        if (m.knockbackRemaining > 0.0f)
        {
            const float step = std::min(m.knockbackRemaining, KNOCKBACK_TRAVEL_SPEED * delta);
            Vec2 pushed = m.node->getPosition() + m.knockbackDirection * step;
            pushed.x = std::clamp(pushed.x, origin.x + m.bodyR,
                                  origin.x + visibleSize.width - m.bodyR);
            pushed.y = std::clamp(pushed.y, origin.y,
                                  origin.y + visibleSize.height - m.bodyR * 2.0f);
            m.node->setPosition(pushed);
            m.knockbackRemaining -= step;

            // 贴墙/驻足单位被推离自己的攻击距离后，需要重新走回阵位。
            // 飞行怪与 Boss 的 Attack 本身包含自由游荡，不切回 Walk。
            if (m.state == MonsterState::Attack && m.type != MonsterType::Flyer &&
                m.type != MonsterType::Boss &&
                (m.targetPos - pushed).length() > m.attackRange + 2.0f)
            {
                m.state = MonsterState::Walk;
                m.attackTimer = 0.0f;
            }
        }
        // 幽灵怪：显形/隐身周期轮转。隐身时半透明（看得见打不中，给玩家预判的线索），
        // 箭矢命中判定在 hitMonsterWithArrow 里跳过隐身个体
        if (m.type == MonsterType::Ghost && m.state != MonsterState::Dead)
        {
            m.ghostTimer -= delta;
            if (m.ghostTimer <= 0.0f)
            {
                m.ghostHidden = !m.ghostHidden;
                m.ghostTimer  = m.ghostHidden ? GHOST_HIDE_TIME : GHOST_SHOW_TIME;
                m.node->setOpacity(m.ghostHidden ? 70 : 255);  // 半透明而非全隐：保留威胁可读性
            }
        }
        switch (m.state)
        {
        case MonsterState::Walk:
        {
            if (m.researchStatus.frozen()) break;
            Vec2 pos    = m.node->getPosition();
            Vec2 target = m.targetPos;  // 出生时已含车道偏移，直线推进不纠偏
            Vec2 dir    = target - pos;
            // 进入开火距离就停下：近战 6px（贴墙），远程 320px（停火线）
            if (dir.length() <= m.attackRange)
            {
                if (m.affix == EliteAffix::Command) _challenge.recordCommanderAtWall();
                if (m.type == MonsterType::Bomber)
                {
                    // 自爆怪：不啃墙，到站直接爆——一次性大伤害 + 爆炸特效。
                    // 被箭/技能提前点死走不到这里（killMonster 直接进 Dead），
                    // 所以"提前点杀不爆"的策略空间天然成立
                    _effects.spawn(0, pos + Vec2(0, m.bodyR), BOMBER_FX_RADIUS, 0.35f);
                    damageWall(attackPower(m), m.instanceId);
                    killMonster(m);
                    break;
                }
                m.state = MonsterState::Attack;
                // 近战/远程到站立刻来一发，不白等一拍；飞行怪不加速——
                // 它的攻击频率严格按间隔走（规格：移动不影响攻击节奏）
                m.attackTimer = m.type == MonsterType::Flyer ? 0.0f : m.attackInterval;
                break;
            }
            dir.normalize();
            // 狂暴怪：血越少跑得越快（线性加速，空血时 +120%）——
            // "要么集火秒掉，要么别碰它"的决策压力来源
            float spd = m.speed * movementScale(m);
            if (m.type == MonsterType::Rager && m.maxHp > 0)
            {
                spd *= 1.0f + (1.0f - static_cast<float>(m.hp) / m.maxHp) * RAGER_SPEED_BOOST;
            }
            // 减速不打断状态机，只在移动这一步打折——麻痹（15%）优先于冰冻（35%）
            const float effSpeed = m.stunTimer > 0.0f ? spd * STUN_SLOW
                                 : m.slowTimer > 0.0f ? spd * FREEZE_SLOW : spd;
            m.node->setPosition(pos + dir * effSpeed * researchMove * delta);
            break;
        }
        case MonsterState::Attack:
        {
            if (m.stunTimer > 0.0f || m.researchStatus.frozen())
            {
                break;  // 麻痹中：不能攻击也不能动（计时器也不走，解除后重新起手）
            }
            // 飞行怪：游荡 ↔ 蓄力停滞 ↔ 发射 的循环。移动与攻击互斥——
            // 要出手就得悬停（前摇看得见，玩家才有"快打断它"的反应窗口）
            if (m.type == MonsterType::Flyer)
            {
                if (m.windupTimer > 0.0f)
                {
                    // 前摇中：悬停不动，计时走完才发射
                    m.windupTimer -= delta * researchAttack;
                    if (m.windupTimer <= 0.0f)
                    {
                        _enemyBolts.fire(m.node->getPosition() + Vec2(0, m.bodyR), laneWallPos(m.lane),
                                      attackPower(m), m.instanceId);
                        m.attackTimer = 0.0f;  // 从发射这一刻重新计下一发，频率恒定
                    }
                    break;
                }
                // 游荡：朝航点飞，叠加垂直正弦摆动让轨迹带弧度；到航点换下一个
                Vec2 pos = m.node->getPosition();
                Vec2 dir = m.wanderTarget - pos;
                if (dir.length() < 14.0f)
                {
                    m.wanderTarget = pickFlyerWaypoint();  // 到航点，换下一个
                    dir            = m.wanderTarget - pos;
                }
                if (dir.lengthSquared() > 1.0f)
                {
                    dir.normalize();
                    m.wanderPhase += FLYER_SWAY_FREQ * delta;
                    // 曲线轨迹：直线速度 + 垂直方向正弦摆动（steering 的雏形）
                    Vec2 sway(-dir.y * sinf(m.wanderPhase) * FLYER_SWAY_AMP,
                              dir.x * sinf(m.wanderPhase) * FLYER_SWAY_AMP);
                    const float effSpeed = (m.slowTimer > 0.0f ? m.speed * FREEZE_SLOW : m.speed) * movementScale(m);
                    m.node->setPosition(pos + (dir * effSpeed + sway) * researchMove * delta);
                }
                m.attackTimer += delta * researchAttack;
                if (m.attackTimer >= m.attackInterval)
                {
                    m.attackTimer = m.attackInterval;  // 钳住不溢出，前摇结束才清零
                    m.windupTimer = FLYER_WINDUP;      // 进入前摇：悬停蓄力
                }
                break;
            }
            // Boss：游荡（复用飞行怪的航点机制）+ 长前摇 + 扇形三连发。
            // 长前摇是玩家的集火窗口——看到橙环亮 1.2 秒，所有技能都该招呼上去
            if (m.type == MonsterType::Boss)
            {
                if (m.windupTimer > 0.0f)
                {
                    m.windupTimer -= delta * researchAttack;
                    if (m.windupTimer <= 0.0f)
                    {
                        // 扇形三连发：以正对城墙点为轴横向散开
                        const Vec2 from = m.node->getPosition() + Vec2(0, m.bodyR);
                        for (int i = 0; i < BOSS_BOLT_COUNT; ++i)
                        {
                            const float off = (i - (BOSS_BOLT_COUNT - 1) / 2.0f) * BOSS_BOLT_SPREAD;
                            _enemyBolts.fire(from, laneWallPos(m.lane) + Vec2(off, 0), attackPower(m), m.instanceId);
                        }
                        m.attackTimer = 0.0f;
                    }
                    break;
                }
                Vec2 pos = m.node->getPosition();
                Vec2 dir = m.wanderTarget - pos;
                if (dir.length() < 20.0f)
                {
                    m.wanderTarget = pickFlyerWaypoint();  // 到航点换下一个（全场自由飞）
                    dir            = m.wanderTarget - pos;
                }
                if (dir.lengthSquared() > 1.0f)
                {
                    dir.normalize();
                    m.wanderPhase += FLYER_SWAY_FREQ * 0.6f * delta;  // Boss 体重大，摆动更沉稳
                    Vec2 sway(-dir.y * sinf(m.wanderPhase) * FLYER_SWAY_AMP * 0.7f,
                              dir.x * sinf(m.wanderPhase) * FLYER_SWAY_AMP * 0.7f);
                    const float effSpeed = (m.slowTimer > 0.0f ? m.speed * FREEZE_SLOW : m.speed) * movementScale(m);
                    m.node->setPosition(pos + (dir * effSpeed + sway) * researchMove * delta);
                }
                m.attackTimer += delta * researchAttack;
                if (m.attackTimer >= m.attackInterval)
                {
                    m.attackTimer = m.attackInterval;
                    m.windupTimer = BOSS_WINDUP;  // 进入大招前摇
                }
                break;
            }
            // 治疗怪：不打城墙，攻击计时复用为治疗脉冲——给半径内友军回血。
            // 阵型克制的核心：它站在怪群后方，逼玩家越过前排点杀后排
            if (m.type == MonsterType::Healer)
            {
                m.attackTimer += delta * researchAttack;
                if (m.attackTimer >= m.attackInterval)
                {
                    m.attackTimer -= m.attackInterval;
                    const Vec2 c  = m.node->getPosition();
                    const float r2 = HEALER_RADIUS * HEALER_RADIUS;
                    for (auto& o : _monsterPool)
                    {
                        if (!o.active || o.state == MonsterState::Dead || &o == &m)
                        {
                            continue;
                        }
                        if ((o.node->getPosition() - c).lengthSquared() < r2 && o.hp < o.maxHp)
                        {
                            o.hp = std::min(o.maxHp, o.hp + m.actionPower);
                        }
                    }
                    _effects.spawn(4, c + Vec2(0, m.bodyR), HEALER_RADIUS, 0.5f);  // 绿环治疗波
                }
                break;
            }
            // 召唤怪：不打城墙，攻击计时复用为召唤计时——在身边造普通怪。
            // 不集火就越打越多；池容量是召唤通胀的天然刹车
            if (m.type == MonsterType::Summoner)
            {
                m.attackTimer += delta * researchAttack;
                if (m.attackTimer >= m.attackInterval)
                {
                    m.attackTimer -= m.attackInterval;
                    const Vec2 at = m.node->getPosition() + Vec2(20.0f, 10.0f);
                    for (int i = 0; i < m.actionPower; ++i)
                    {
                        spawnMinion(MonsterType::Normal, at + Vec2(8.0f * i, 0.0f));
                    }
                    _effects.spawn(0, at, 30.0f, 0.25f);  // 召唤出现的小爆光
                }
                break;
            }
            m.attackTimer += delta * researchAttack;
            if (m.attackTimer >= m.attackInterval)
            {
                m.attackTimer -= m.attackInterval;
                if (m.type == MonsterType::Ranged)
                {
                    // 远程：发射弹丸，伤害在弹丸命中城墙时结算
                    _enemyBolts.fire(m.node->getPosition() + Vec2(0, m.bodyR), laneWallPos(m.lane),
                                  attackPower(m), m.instanceId);
                }
                else
                {
                    damageWall(attackPower(m), m.instanceId);  // 近战：直接啃
                }
            }
            break;
        }
        case MonsterState::Dead:
            m.active = false;
            m.node->setVisible(false);
            break;
        }
    }
}

// ---------------------------------------------------------------------------
// 开关卡：清场（三池全收）+ 城墙满血 + 回到该关第 1 波。
// 注意全程没有 new/delete——对象本来就是池化的，"重置"只是改状态位，
// 这也是对象池的红利之一：重开一局是 O(池大小) 的零分配操作
// ---------------------------------------------------------------------------
void MainScene::clearField()
{
    stopContinuousFire();
    clearCoinPickups();
    _archer.clear();
    for (auto& m : _monsterPool)
    {
        m.active = false;
        m.node->setScale(1.0f);
        m.node->setVisible(false);
    }
    _enemyBolts.clear();
    // 技能侧同步清场：火球/特效/待落箭雨
    _fireballs.clear();
    _researchCasts.clear();
    _castleDefense.clearProjectiles();
    _castleDefenseView.clearProjectiles();
    _effects.clear();
    _arrowRain.clear();
}

void MainScene::showEntryMenu()
{
#if CG_DEBUG_TOOLS
    showDevelopmentMenu();
#else
    showCampaignMenu();
#endif
}

bool MainScene::isCampaignCityMenuOpen() const
{
    return _mode->home == HomeKind::CampaignCity && _gameState == GameState::menu1 &&
           _campaignMenuPanel && _campaignMenuPanel->isVisible();
}

// 离开主城：城内面板收起，镜头回到战场。城墙是共享世界里的独立部件，不随面板收起。
void MainScene::hideCampaignMenu()
{
    if (_campaignTransitioning)
    {
        _worldRoot->stopAllActions();
    }
    _campaignTransitioning = false;
    _battleRoot->setVisible(true);
    _campaignMenuPanel->setVisible(false);
    _campaignMenuPanel->setPosition(Vec2::ZERO);
    _worldRoot->setPosition(Vec2::ZERO);
}

void MainScene::setCombatControlsVisible(bool visible)
{
    _skillHud.setControlsVisible(visible);
}

void MainScene::showModeSelect()
{
    stopContinuousFire();
    clearField();
    _castleDefenseView.setFacilities(0, 0);
    _settlementView.hide();
    clearLevelModifiers();
    _upgradePanel->setVisible(false);
    _choicePanel->setVisible(false);
    hideCampaignMenu();
    _roguelikeMenuPanel->setVisible(false);
    _modeSelectPanel->setVisible(true);
#if CG_DEBUG_TOOLS
    _developmentMenuPanel->setVisible(false);
#endif
    _runBuffLabel->setVisible(false);
    _gameState = GameState::menu1;
    setCombatControlsVisible(false);
    AXLOGI("[GameModes] selection opened");
}

void MainScene::showCampaignMenu(bool animateReturn)
{
    const bool returningFromBattle = animateReturn ||
        (_settlementView.isVisible() && _mode->home == HomeKind::CampaignCity);
    stopContinuousFire();
    _battleSettings.hide();
    clearField();
    _mode = &profileFor(GameMode::Campaign);
    _settlementView.hide();
    clearLevelModifiers();
    _upgradePanel->setVisible(false);
    _choicePanel->setVisible(false);
    hideCampaignMenu();
    _roguelikeMenuPanel->setVisible(false);
    _modeSelectPanel->setVisible(false);
#if CG_DEBUG_TOOLS
    _developmentMenuPanel->setVisible(false);
#endif
    _campaignMenuPanel->open();
    _archer.resetAim();
    _archer.resetCooldown();
    _archer.refreshLoaded(currentCombatStats());
    _runBuffLabel->setVisible(false);
    _gameState = GameState::menu1;
    setCombatControlsVisible(false);
    refreshWallPlaque();
    refreshCampaignFacilities();
    refreshEconomyHUD();
    const float pan = ModeHomePanel::cityPanDistance(_director->getVisibleSize());
    _campaignMenuPanel->setPosition(Vec2(0.0f, -pan));
    if (returningFromBattle)
    {
        _campaignTransitioning = true;
        _worldRoot->setPosition(Vec2::ZERO);
        _battleRoot->setVisible(true);
        _worldRoot->runAction(Sequence::create(
            EaseSineInOut::create(MoveTo::create(1.10f, Vec2(0.0f, pan))),
            CallFunc::create([this]() {
                _campaignTransitioning = false;
                _battleRoot->setVisible(false);
            }), nullptr));
    }
    else
    {
        _battleRoot->setVisible(false);
        _worldRoot->setPosition(Vec2(0.0f, pan));
    }
    AXLOGI("[CampaignCity] home opened: returnFromBattle={}", returningFromBattle);
}

void MainScene::showRoguelikeMenu()
{
    stopContinuousFire();
    clearField();
    _castleDefenseView.setFacilities(0, 0);
    _mode = &profileFor(GameMode::Endless);
    _settlementView.hide();
    clearLevelModifiers();
    _upgradePanel->setVisible(false);
    _choicePanel->setVisible(false);
    hideCampaignMenu();
    _roguelikeMenuPanel->setVisible(false);
    _modeSelectPanel->setVisible(false);
#if CG_DEBUG_TOOLS
    _developmentMenuPanel->setVisible(false);
#endif
    _roguelikeMenuPanel->open();
    _runBuffLabel->setVisible(false);
    _gameState = GameState::menu1;
    setCombatControlsVisible(false);
    refreshEconomyHUD();
    AXLOGI("[ModeNavigation] home opened: mode=roguelike");
}

void MainScene::showCurrentModeMenu()
{
    switch (_mode->home)
    {
    case HomeKind::CampaignCity: showCampaignMenu(); break;
    case HomeKind::EndlessHome: showRoguelikeMenu(); break;
    case HomeKind::EntryMenu: showEntryMenu(); break;
    }
}

#if CG_DEBUG_TOOLS
void MainScene::showDevelopmentMenu()
{
    stopContinuousFire();
    _battleSettings.hide();
    clearField();
    _castleDefenseView.setFacilities(0, 0);
    _settlementView.hide();
    clearLevelModifiers();
    _upgradePanel->setVisible(false);
    _choicePanel->setVisible(false);
    hideCampaignMenu();
    _roguelikeMenuPanel->setVisible(false);
    _modeSelectPanel->setVisible(false);
    _developmentMenuPanel->setVisible(true);
    _runBuffLabel->setVisible(false);
    _gameState = GameState::menu1;
    setCombatControlsVisible(false);
    refreshEconomyHUD();
    AXLOGI("[DevelopmentMenu] opened");
}

void MainScene::selectDevelopmentMode(DevelopmentMenuEntry entry)
{
    _developmentMenuPanel->setVisible(false);
    switch (entry)
    {
    case DevelopmentMenuEntry::Core:
        AXLOGI("[DevelopmentMenu] selected: mode=core");
        selectMode(GameMode::Core);
        break;
    case DevelopmentMenuEntry::Campaign:
        AXLOGI("[DevelopmentMenu] selected: mode=campaign");
        selectMode(GameMode::Campaign);
        break;
    case DevelopmentMenuEntry::Roguelike:
        AXLOGI("[DevelopmentMenu] selected: mode=roguelike");
        selectMode(GameMode::Endless);
        break;
    }
}
#endif

void MainScene::selectMode(GameMode mode)
{
    _mode = &profileFor(mode);
    _modeSelectPanel->setVisible(false);
#if CG_DEBUG_TOOLS
    _developmentMenuPanel->setVisible(false);
#endif
    AXLOGI("[GameModes] selected: mode={}", _mode->id);
    _runBuffs.reset();
    refreshRunBuffHUD();
    // 启动方式的差别只在这里：核心直接开打，闯关与无尽先去各自的主页。
    switch (_mode->home)
    {
    case HomeKind::EndlessHome: showRoguelikeMenu(); break;
    case HomeKind::CampaignCity: showCampaignMenu(); break;
    case HomeKind::EntryMenu: startRun(); break;
    }
}

void MainScene::beginCampaignBattle()
{
    if (_campaignTransitioning) return;
    AXLOGI("[CampaignCity] wall selected: stage={}",
           GameData::getInstance().nextStage());
    _runBuffs.reset();
    refreshRunBuffHUD();
    const int pendingStage = GameData::getInstance().pendingCampaignRewardStage();
    if (pendingStage > 0)
    {
        _pendingSettlement.reset();
        offerCampaignReward(pendingStage);
        return;
    }
    refreshCampaignFacilities();
    _campaignTransitioning = true;
    _battleRoot->setVisible(true);
    _worldRoot->runAction(Sequence::create(
        EaseSineInOut::create(MoveTo::create(1.10f, Vec2::ZERO)),
        CallFunc::create([this]() {
            _campaignTransitioning = false;
            startRun();
        }), nullptr));
}

// 闯关从主城里的“下一关”开局；核心与无尽没有关卡进度，从各自的起点开局。
void MainScene::startRun()
{
    if (_mode->waveSource == WaveSource::CampaignLevel)
    {
        const int stage = GameData::getInstance().nextStage();
        _levelIndex = static_cast<size_t>(stage - 1);
    }
    launchRun();
}

// 重开本局：闯关重打当前关（不看存档里的下一关），其余玩法与重新开局相同。
void MainScene::restartRun()
{
    launchRun();
}

// 三种玩法共用的开局路径：重置战场 → 按档案取波次 → 刷新界面。
void MainScene::launchRun()
{
    _runBuffs.reset();
    resetBattleForRun();
    configureWaves();
    applyLevelModifiers();
    refreshRunBuffHUD();
    AXLOGI("[{}] run started: stage={}, waves={}, wallHP={}, arrowDamage={}, multiShot={}, fireInterval={:.3f}",
           _mode->logTag, _levelIndex + 1, _waveDirector.waves().size(), _wallHP,
           GameData::getInstance().arrowDamage(), GameData::getInstance().multiShotCount(),
           currentCombatStats().fireInterval);
}

void MainScene::configureWaves()
{
    switch (_mode->waveSource)
    {
    case WaveSource::CoreBaseline:
    {
        std::vector<WaveConfig> coreWaves;
        const auto& sourceLevels = CampaignCatalog::shared().coreBattle().empty()
                                       ? CampaignCatalog::shared().campaign().levels()
                                       : CampaignCatalog::shared().coreBattle().levels();
        for (const auto& level : sourceLevels)
        {
            coreWaves.insert(coreWaves.end(), level.waves.begin(), level.waves.end());
        }
        _levelIndex = 0;
        _waveDirector.setWaves(std::move(coreWaves));
        break;
    }
    case WaveSource::CampaignLevel:
        activateLevel(_levelIndex, true);
        _waveDirector.restart();  // 下一帧 updateWaves 自动 beginWave(0)
        break;
    case WaveSource::EndlessGenerated:
        _endlessWaveNumber     = 1;
        _endlessCompletedWaves = 0;
        prepareEndlessWave(1);
        break;
    }
    refreshWallPlaque();
}

// 城门铭牌：闯关显示关数（主城里是下一关，战斗中是当前关），其余玩法显示档案里的名字。
void MainScene::refreshWallPlaque()
{
    if (!_castleWall) return;
    if (_mode->plaque)
    {
        _castleWall->setPlaque(_mode->plaque);
        return;
    }
    const int stage = _gameState == GameState::menu1
        ? GameData::getInstance().nextStage()
        : static_cast<int>(_levelIndex) + 1;
    _castleWall->setPlaque(StringUtils::format("%d", stage));
}

void MainScene::resetBattleForRun()
{
    stopContinuousFire();
    _battleSettings.hide();
    clearField();
    const CampaignBattleSupplies supplies = _mode->consumesCampaignSupplies
        ? GameData::getInstance().consumeCampaignSupplies() : CampaignBattleSupplies{};
    _wallMaxHP = GameData::getInstance().wallMaxHealth() + (supplies.wallKit ? 20 : 0);
    _wallHP    = _wallMaxHP;
    configureResearchBattle();
    _skillResources.reset(supplies.manaCharm ? 2.0f : 0.0f);
    _aimingSkill = -1;
    _aimDragging = false;
    _archer.resetCooldown();
    _skillHud.hideIndicator();
    _arrowRain.clear();
    _settlementView.hide();
    _upgradePanel->setVisible(false);
    _choicePanel->setVisible(false);
    hideCampaignMenu();
    _roguelikeMenuPanel->setVisible(false);
    _modeSelectPanel->setVisible(false);
#if CG_DEBUG_TOOLS
    _developmentMenuPanel->setVisible(false);
#endif
    _skillHud.hideHint();
    _pendingSettlement.reset();
    _campaignRewards.reset();
    _gameState = GameState::update;
    setCombatControlsVisible(true);
    GameData::getInstance().startRun();
    refreshEconomyHUD();
}

#if CG_DEBUG_TOOLS
// 调试跳波：跳到指定波（清场 + 城墙满血——跳波是为了能立刻开测，
// 城墙 0 血时波次状态机是冻结的，不回血跳了也不出怪；击杀数保留便于对比）
void MainScene::gotoWave(int offset)
{
    if (_waveDirector.waves().empty())
    {
        return;
    }
    int next = static_cast<int>(_waveDirector.index()) + offset;
    next     = std::clamp(next, 0, static_cast<int>(_waveDirector.waves().size()) - 1);
    clearField();
    _wallMaxHP = GameData::getInstance().wallMaxHealth();
    _wallHP    = _wallMaxHP;
    beginWave(static_cast<size_t>(next));
    AXLOGI("[Campaign] sandbox wave jump: stage={}, wave={}", _levelIndex + 1, next + 1);
}

void MainScene::sandboxGotoLevel(int offset)
{
    _mode = &profileFor(GameMode::Campaign);
    const int next = std::clamp(static_cast<int>(_levelIndex) + offset, 0,
                                static_cast<int>(CampaignCatalog::shared().campaign().levels().size()) - 1);
    _levelIndex = static_cast<size_t>(next);
    restartRun();
    AXLOGI("[Campaign] sandbox level jump: stage={}", next + 1);
}
#endif  // CG_DEBUG_TOOLS

// ---------------------------------------------------------------------------
// 城墙扣血统一入口：近战啃咬和远程弹丸都走这里，城破判定只有一处
// ---------------------------------------------------------------------------
void MainScene::damageWall(int dmg, MonsterInstanceId source, DamageKind kind)
{
    if (_wallHP <= 0 || dmg <= 0) return;
#if CG_DEBUG_TOOLS
    if (_sandboxInvincibleWall)
    {
        return;
    }
#endif
    auto& data = GameData::getInstance();
    const auto result = resolveCombatDamage(static_cast<float>(_wallHP), dmg, data.wallArmor(), data.wallReflection(), kind);
    _wallHP = static_cast<int>(result.remainingHealth);
    // 先完成本次攻击的反伤和击杀奖励，再结算城破；死亡/回收后的弹丸来源不接收反伤。
    if (result.reflected > 0)
        if (auto* attacker = livingMonster(source))
        {
            damageMonster(*attacker, result.reflected, DamageKind::Reflected);
            AXLOGD("[Progression][DamageReflection] wall received={}, returned to monster={} damage={}", result.applied, source, result.reflected);
        }
    refreshCombatHUD();
    AXLOGD("[Progression][DamageReflection][Wall] health={}, kills={}", _wallHP, data.economy().runKills());
    if (_wallHP == 0)
    {
        // 城破后波次状态机冻结（updateWaves 守卫），随后显示结算。
        AXLOGI("[Progression][DamageReflection][Campaign] wall destroyed: entering defeat settlement");
        showSettlement(false);
    }
}

void MainScene::initEconomyUI()
{
    _coinCrate = SupplyCrateView::create(wall_supply_art::Kind::Coins);
    _worldRoot->addChild(_coinCrate, 2);
    _crystalCrate = SupplyCrateView::create(wall_supply_art::Kind::Crystals);
    _worldRoot->addChild(_crystalCrate, 2);

    _coinLabel = NumberView::create(NumberView::Style::Coins);
    _worldRoot->addChild(_coinLabel, 3);

    _crystalLabel = NumberView::create(NumberView::Style::Crystals);
    _worldRoot->addChild(_crystalLabel, 3);

    _settlementView.init(this);
    _upgradePanel = UpgradePanel::create();
    _upgradePanel->setStartRunCallback([this]() { startRun(); });
    _upgradePanel->setPurchaseCallback([this]() {
        refreshCampaignFacilities();
        refreshEconomyHUD();
    });
    _upgradePanel->setCloseCallback([this]() {
        showCampaignMenu();
        AXLOGI("[Progression][CampaignCity] workshop closed");
    });
    addChild(_upgradePanel, 30);

    _choicePanel = ThreeChoicePanel::create();
    _choicePanel->setChoiceCallback([this](size_t index) {
        if (_mode->offersCampaignRewards && _campaignRewards.hasPendingOffer())
        {
            chooseCampaignReward(_campaignRewards.choices()[index]);
        }
        else if (_runBuffs.hasPendingOffer())
        {
            chooseRunBuff(_runBuffs.choices()[index]);
        }
    });
    addChild(_choicePanel, 50);

    _modeSelectPanel = ModeSelectPanel::create();
    _modeSelectPanel->setChoiceCallback(
        [this](bool endless) { selectMode(endless ? GameMode::Endless : GameMode::Campaign); });
    addChild(_modeSelectPanel, 45);

    _campaignMenuPanel = ModeHomePanel::create(ModeHomeKind::Campaign);
    _campaignMenuPanel->setStartCallback([this]() { beginCampaignBattle(); });
    _campaignMenuPanel->setWorkshopCallback([this]() {
        if (_campaignTransitioning || !isCampaignCityMenuOpen() || _upgradePanel->isVisible()) return;
        // A facility is a modal over the city; hiding the city also resets its camera to the battlefield.
        _upgradePanel->openAt(UpgradePanel::Section::Attributes);
        AXLOGI("[Progression][CampaignCity] workshop opened");
    });
    _worldRoot->addChild(_campaignMenuPanel, 0);

    _roguelikeMenuPanel = ModeHomePanel::create(ModeHomeKind::Roguelike);
    _roguelikeMenuPanel->setStartCallback([this]() {
        AXLOGI("[ModeNavigation] battle requested: mode=roguelike");
        startRun();
    });
    addChild(_roguelikeMenuPanel, 43);

#if CG_DEBUG_TOOLS
    _developmentMenuPanel = DevelopmentMenuPanel::create();
    _developmentMenuPanel->setChoiceCallback(
        [this](DevelopmentMenuEntry entry) { selectDevelopmentMode(entry); });
    addChild(_developmentMenuPanel, 46);
#endif

    _runBuffLabel = Label::createWithSystemFont("", "Arial", 21);
    _runBuffLabel->setTextColor(Color4B(250, 220, 125, 255));
    addChild(_runBuffLabel, 5);

    refreshEconomyHUD();
    refreshRunBuffHUD();
}

void MainScene::layoutEconomyUI(const Vec2& origin, float right, float top)
{
    refreshEconomyHUD();
    const auto visibleSize = _director->getVisibleSize();
    _upgradePanel->layout(origin, visibleSize);
    _choicePanel->layout(origin, visibleSize);
    _modeSelectPanel->layout(origin, visibleSize);
    _campaignMenuPanel->layout(origin, visibleSize);
    _roguelikeMenuPanel->layout(origin, visibleSize);
#if CG_DEBUG_TOOLS
    _developmentMenuPanel->layout(origin, visibleSize);
#endif
    _runBuffLabel->setPosition(Vec2(origin.x + visibleSize.width * 0.5f, top - 64.0f));
    _settlementView.layout(origin, visibleSize);
}

void MainScene::updateCoinPickups(float delta)
{
    const auto visibleSize = _director->getVisibleSize();
    const auto origin = _director->getVisibleOrigin();
    const auto supplies = wallSupplyRects(origin, visibleSize);
    const Vec2 target(supplies[0].getMidX(),
                      supplies[0].getMinY() + supplies[0].size.height * 0.58f);
    if (_coinPickups.update(delta, target))
        refreshEconomyHUD();
}

void MainScene::clearCoinPickups()
{
    if (_coinPickups.clear())
        refreshEconomyHUD();
}

void MainScene::refreshEconomyHUD()
{
    if (!_coinLabel)
    {
        return;
    }
    const auto& economy = GameData::getInstance().economy();
    const long long visibleCoins = static_cast<long long>(economy.totalCoins()) +
                                   (economy.runActive() ? economy.runCoins() : 0) -
                                   _coinPickups.pendingAmount();
    _coinLabel->setString(StringUtils::format("%lld", std::max(0LL, visibleCoins)));
    _crystalLabel->setString(StringUtils::format("%d", economy.totalCrystals()));

    const auto visibleSize = _director->getVisibleSize();
    const auto origin = _director->getVisibleOrigin();
    const auto supplies = wallSupplyRects(origin, visibleSize);
    _coinCrate->layout(supplies[0]);
    _crystalCrate->layout(supplies[1]);
    _coinLabel->setMaxWidth(supplies[0].size.width - 18.0f);
    _crystalLabel->setMaxWidth(supplies[1].size.width - 18.0f);
    _coinLabel->setPosition(Vec2(supplies[0].getMidX(),
                                 supplies[0].getMinY() + supplies[0].size.height * 0.22f));
    _crystalLabel->setPosition(Vec2(supplies[1].getMidX(),
                                    supplies[1].getMinY() + supplies[1].size.height * 0.22f));
}

void MainScene::refreshRunBuffHUD()
{
    if (!_runBuffLabel)
    {
        return;
    }
    std::string text;
    for (size_t i = 0; i < RunBuffModel::BUFF_COUNT; ++i)
    {
        const auto id = static_cast<RunBuffId>(i);
        const int stack = _runBuffs.stacks(id);
        if (stack <= 0)
        {
            continue;
        }
        if (!text.empty()) text += "   ";
        text += StringUtils::format("%s Lv.%d", RunBuffModel::definition(id).name, stack);
    }
    _runBuffLabel->setString(text);
    _runBuffLabel->setVisible(_mode->appliesRunBuffs && !text.empty());
}

void MainScene::offerRunBuff()
{
    const uint32_t seed = static_cast<uint32_t>(rand()) ^
                          static_cast<uint32_t>(_endlessWaveNumber) * 0x9E3779B9u;
    if (!_runBuffs.beginOffer(seed))
    {
        AXLOGW("[GameModes][Roguelike] offer rejected because another offer is pending");
        return;
    }
    stopContinuousFire();
    _gameState   = GameState::pause;
    _aimingSkill = -1;
    _aimDragging = false;
    _skillHud.hideIndicator();
    std::array<ThreeChoiceCard, ThreeChoicePanel::CHOICE_COUNT> cards;
    const Color4B accents[] = {
        Color4B(235, 178, 61, 255), Color4B(77, 199, 163, 255),
        Color4B(235, 87, 82, 255), Color4B(87, 158, 245, 255),
    };
    for (size_t i = 0; i < cards.size(); ++i)
    {
        const auto id          = _runBuffs.choices()[i];
        const auto& definition = RunBuffModel::definition(id);
        const int current      = _runBuffs.stacks(id);
        cards[i] = ThreeChoiceCard{
            definition.name,
            definition.description,
            StringUtils::format("当前层数 %d  ->  %d", current,
                                std::min(current + 1, definition.maxStacks)),
            accents[static_cast<size_t>(id)],
        };
    }
    _choicePanel->open("无尽增益 · 三选一", "仅本次无尽守城生效，失败后全部清空", cards);
    AXLOGI("[GameModes][Roguelike] offer opened: endlessWave={}, offer={}", _endlessWaveNumber,
           _runBuffs.offerCount());
}

void MainScene::chooseRunBuff(RunBuffId id)
{
    if (!_runBuffs.select(id))
    {
        AXLOGW("[GameModes][Roguelike] invalid selection ignored: id={}", static_cast<int>(id));
        return;
    }
    _choicePanel->setVisible(false);
    refreshRunBuffHUD();
    AXLOGI("[GameModes][Roguelike] selected: key={}, stacks={}", RunBuffModel::definition(id).key,
           _runBuffs.stacks(id));
    advanceEndlessWave();
}

void MainScene::offerCampaignReward(int stage)
{
    _campaignRewards.reset();
    const uint32_t seed = 0xC0FFEEu ^ static_cast<uint32_t>(stage) * 0x85EBCA6Bu;
    if (!_campaignRewards.beginOffer(seed, GameData::getInstance().campaignRewardContext(stage)))
    {
        AXLOGW("[GameModes][CampaignReward] offer rejected: stage={}", stage);
        return;
    }
    stopContinuousFire();
    _gameState   = GameState::pause;
    _aimingSkill = -1;
    _aimDragging = false;
    _skillHud.hideIndicator();

    std::array<ThreeChoiceCard, ThreeChoicePanel::CHOICE_COUNT> cards;
    for (size_t i = 0; i < cards.size(); ++i)
    {
        const auto id          = _campaignRewards.choices()[i];
        const auto& definition = CampaignRewardModel::definition(id);
        constexpr ChoiceIcon icons[] = {ChoiceIcon::Coins, ChoiceIcon::Crystals,
                                        ChoiceIcon::Supplies, ChoiceIcon::WallKit,
                                        ChoiceIcon::ManaCharm};
        cards[i] = ThreeChoiceCard{
            definition.name,
            CampaignRewardModel::description(id, stage),
            "",
            definition.tactical ? Color4B(113, 214, 179, 255)
                                : Color4B(235, 190, 88, 255),
            icons[static_cast<size_t>(id)],
        };
    }
    _choicePanel->open("选择战利品", "", cards, true);
    AXLOGI("[GameModes][CampaignReward] offer opened: stage={}", stage);
}

void MainScene::chooseCampaignReward(CampaignRewardId id)
{
    const int stage = _campaignRewards.stage();
    if (!_campaignRewards.select(id))
    {
        AXLOGW("[GameModes][CampaignReward] invalid selection ignored: stage={}, id={}", stage,
               static_cast<int>(id));
        return;
    }
    const bool claimed = GameData::getInstance().claimCampaignReward(stage, id);
    if (!claimed)
    {
        const int pendingStage = GameData::getInstance().pendingCampaignRewardStage();
        if (pendingStage > 0)
        {
            offerCampaignReward(pendingStage);
            return;
        }
    }
    _choicePanel->setVisible(false);
    refreshEconomyHUD();
    if (_pendingSettlement)
    {
        const auto result = *_pendingSettlement;
        _pendingSettlement.reset();
        presentSettlement(result, true, claimed ? CampaignRewardModel::definition(id).name : "");
    }
    else
    {
        beginCampaignBattle();
    }
}

void MainScene::showSettlement(bool victory)
{
    if (_settlementView.isVisible())
    {
        return;
    }
    clearCoinPickups();
    const int stage = static_cast<int>(_levelIndex) + 1;
    SettlementSummary result;
    switch (_mode->settlement)
    {
    case SettlementKind::Endless:
        result = GameData::getInstance().settleEndlessRun();
        break;
    case SettlementKind::Practice:
        result = GameData::getInstance().settlePracticeRun(victory);
        break;
    case SettlementKind::Campaign:
        result = GameData::getInstance().settleRun(victory, stage,
                                                    currentLevel().clearCrystals);
        break;
    }
    if (!result.committed)
    {
        return;
    }
    if (_mode->offersCampaignRewards && result.stageAdvanced &&
        GameData::getInstance().pendingCampaignRewardStage() == stage)
    {
        _pendingSettlement = result;
        refreshEconomyHUD();
        offerCampaignReward(stage);
        return;
    }
    presentSettlement(result, victory);
}

void MainScene::presentSettlement(const SettlementSummary& result, bool victory, const char* rewardName)
{
    stopContinuousFire();
    _gameState = GameState::end;
    _aimingSkill = -1;
    _aimDragging = false;
    _skillHud.hideIndicator();
    _skillHud.hideHint();

    const auto& economy = GameData::getInstance().economy();
    SettlementView::Presentation presentation;
    presentation.result = result;
    switch (_mode->settlement)
    {
    case SettlementKind::Practice: presentation.mode = SettlementView::Mode::Core; break;
    case SettlementKind::Endless: presentation.mode = SettlementView::Mode::Endless; break;
    case SettlementKind::Campaign: presentation.mode = SettlementView::Mode::Campaign; break;
    }
    presentation.victory = victory;
    presentation.hasNextStage = GameData::getInstance().hasUnclearedStages();
    presentation.completedWaves = _endlessCompletedWaves;
    presentation.totalCoins = economy.totalCoins();
    presentation.totalCrystals = economy.totalCrystals();
    presentation.rewardName = rewardName;
    if (_challenge.active())
    {
        presentation.challengeText = _modifiers.challengeSummary(_challenge.spec());
        presentation.challengeMet = victory && _challenge.met();
    }
    _briefing.hide();
    _settlementView.present(presentation);
    _upgradePanel->setStartRunCallback([this]() { startRun(); });
    _upgradePanel->setStartButtonText(_settlementView.restartText());
    const auto visibleSize = _director->getVisibleSize();
    const auto origin = _director->getVisibleOrigin();
    layoutEconomyUI(origin, origin.x + visibleSize.width, origin.y + visibleSize.height);
    refreshEconomyHUD();
}
// =========================== 技能系统（M1） ===========================
// 三段式：点按钮（tryAimSkill 进瞄准）→ 点战场（castSkill 释放）→ 结算。
// 双资源模型：冷却（每技能独立计时）+ 蓝量（全局共享、自动回复）——
// 冷却管"节奏"，蓝量管"取舍"，两个旋钮策划可以分别调。
// ---------------------------------------------------------------------------


bool MainScene::isSkillAvailable(SkillId id) const
{
    if (_researchBattle)
    {
        const int slot = static_cast<int>(id);
        return slot >= 0 && slot < ResearchSpellLoadout::COUNT && _battleSpells[slot] != ResearchSpellId::None;
    }
    // 五关拆分前的稳定核心基线默认开放三项基础技能。这里只改变本局可用性，
    // 不调用解锁接口，因此不会绕过闯关进度写入玩家存档。
    if (_mode->opensBaselineSkills && id != SkillId::Lightning)
    {
        return true;
    }
    return GameData::getInstance().isSkillUnlocked(id);
}

// 点技能按钮：再点同一个 = 取消；冷却中/蓝不足 → 提示
void MainScene::tryAimSkill(int index)
{
    if (index < 0 || index >= SKILL_COUNT)
    {
        return;
    }
    if (!isSkillAvailable(static_cast<SkillId>(index)))
    {
        if (_researchBattle)
        {
            _skillHud.showHint("此槽未携带法术，请在工坊的法术详情中选择", 1.8f);
            return;
        }
        const auto& definition = GameData::getInstance().skillDefinition(static_cast<SkillId>(index));
        _skillHud.showHint(definition.unlockStage > 0
                               ? StringUtils::format("技能尚未解锁：第 %d 关自动解锁", definition.unlockStage)
                               : "技能尚未解锁，可在结算后的城堡工坊购买", 1.8f);
        return;
    }
    if (_aimingSkill == index)
    {
        _aimingSkill = -1;  // 取消瞄准
        _aimDragging = false;
        _skillHud.hideIndicator();
        _skillHud.hideHint();
        return;
    }
    const auto availability = _skillResources.availability(
        index, GameData::getInstance().spellManaCostMultiplier());
    if (availability == SkillResources::Availability::CoolingDown)
    {
        _skillHud.showHint("技能冷却中…", 1.2f);
        return;
    }
    if (availability == SkillResources::Availability::NotEnoughMana)
    {
        _skillHud.showHint("蓝量不足！", 1.2f);
        return;
    }
    _aimingSkill = index;
    const char* names[SKILL_COUNT] = {"火球", "冰冻", "箭雨", "闪电"};
    const std::string name = _researchBattle ? equippedSpellName(index) : names[index];
    _skillHud.showHint(StringUtils::format("「%s」在战场按下选择落点，抬起释放", name.c_str()), 0.0f);
    // 注意：预瞄阶段不显示范围圈——在战场上按下才出现（Stark 定的交互规格）
    AXLOGD("[Progression] aiming spell: {}", name);
}

void MainScene::updateAimIndicator(const Vec2& pos)
{
    if (_aimingSkill < 0)
        return;
    float radius = ArrowRain::AREA_RADIUS;
    float directRadius = 0.0f;
    switch (static_cast<SkillType>(_aimingSkill))
    {
    case SkillType::Fireball: radius = FIREBALL_RADIUS; break;
    case SkillType::Freeze: radius = FREEZE_RADIUS; break;
    case SkillType::Lightning:
        radius = LIGHTNING_RADIUS;
        directRadius = LIGHTNING_DIRECT_R;
        break;
    default: break;
    }
    if (_researchBattle && _aimingSkill < ResearchSpellLoadout::COUNT)
    {
        radius = std::min(_battleSpellStats[_aimingSkill].radius, _director->getVisibleSize().height);
        const auto element = researchSpellElement(_battleSpells[_aimingSkill]);
        _skillHud.showIndicator(element == SpellElement::Fire ? 0 : element == SpellElement::Ice ? 1 : 3, pos, radius, 0);
        return;
    }
    _skillHud.showIndicator(_aimingSkill, pos, radius, directRadius);
}

// 释放技能：扣蓝、进冷却、按类型结算。落点=手指抬起/鼠标点击处（世界坐标）
void MainScene::castSkill(const Vec2& pos)
{
    const int i = _aimingSkill;
    if (i < 0)
    {
        return;
    }
    // 二次校验：瞄准期间蓝量可能被其他释放扣掉，释放前必须再看一眼
    if (!_skillResources.spend(i, GameData::getInstance().spellManaCostMultiplier()))
    {
        _aimingSkill = -1;
        _aimDragging = false;
        _skillHud.hideIndicator();
        _skillHud.hideHint();
        return;
    }
    noteChallengeSpell();
    _aimingSkill    = -1;
    _aimDragging    = false;
    _skillHud.hideIndicator();
    _skillHud.hideHint();

    if (_researchBattle && i < ResearchSpellLoadout::COUNT)
    {
        const auto id = _battleSpells[i];
        _researchCasts.schedule(id, _battleSpellStats[i], {pos.x, pos.y});
        if (researchSpellElement(id) == SpellElement::Fire) _fireballs.launch(_archer.position(), pos);
        AXLOGI("[Progression] cast spell: key={}, damage={}, pulses={}, mana={}", researchSpellKey(id),
            _battleSpellStats[i].damage, _battleSpellStats[i].pulses, _skillResources.mana());
        return;
    }
    switch (static_cast<SkillType>(i))
    {
    case SkillType::Fireball:
    {
        // 火球不是立即结算：先有 0.6s 抛物线弹体，落点才爆炸（打击感的来源）
        _fireballs.launch(_archer.position(), pos);
        break;
    }
    case SkillType::Freeze:
    {
        // AOE 判定：落点圆心 vs 每个怪的身体中心，距离平方比较（不开根号）
        const float r2 = FREEZE_RADIUS * FREEZE_RADIUS;
        for (auto& m : _monsterPool)
        {
            if (!m.active || m.state == MonsterState::Dead)
            {
                continue;
            }
            Vec2 bodyCenter = m.node->getPosition() + Vec2(0, m.bodyR);
            if ((bodyCenter - pos).lengthSquared() < r2)
            {
                m.slowTimer = FREEZE_DURATION;  // 减速挂计时器，移动时打折
            }
        }
        _effects.spawn(1, pos, FREEZE_RADIUS, FREEZE_DURATION);  // 冰冻区域视觉
        break;
    }
    case SkillType::ArrowRain:
    {
        _arrowRain.schedule(pos);
        break;
    }
    case SkillType::Lightning:
    {
        // 闪电（原作电系）：雷只劈【中心点】——直击半径内的最近怪吃致命一击，
        // 劈空则没有主目标击杀；外圈到作用半径之间的怪各自掷一次麻痹判定。
        // 伤害与控制分离，和火球的"全灭"拉开定位。
        // 注意：麻痹用的是和冰冻一样的计时器裸实现，通用 buff/debuff 框架留给 M2
        const float directR2 = LIGHTNING_DIRECT_R * LIGHTNING_DIRECT_R;  // 直击圈
        const float auraR2   = LIGHTNING_RADIUS * LIGHTNING_RADIUS;      // 麻痹圈
        Monster* nearest     = nullptr;
        float nearestDistSq  = FLT_MAX;
        for (auto& m : _monsterPool)  // 第一遍：直击圈内找最近主目标
        {
            if (!m.active || m.state == MonsterState::Dead)
            {
                continue;
            }
            Vec2 bodyCenter = m.node->getPosition() + Vec2(0, m.bodyR);
            const float d2  = (bodyCenter - pos).lengthSquared();  // 不开根号比远近
            if (d2 < directR2 && d2 < nearestDistSq)
            {
                nearestDistSq = d2;
                nearest       = &m;
            }
        }
        for (auto& m : _monsterPool)  // 第二遍：麻痹圈内非主目标概率麻痹
        {
            if (!m.active || m.state == MonsterState::Dead || &m == nearest)
            {
                continue;
            }
            Vec2 bodyCenter = m.node->getPosition() + Vec2(0, m.bodyR);
            if ((bodyCenter - pos).lengthSquared() < auraR2 &&
                static_cast<float>(rand()) / RAND_MAX < LIGHTNING_STUN_CHANCE)
            {
                m.stunTimer = LIGHTNING_STUN_TIME;  // 范围怪：概率麻痹
            }
        }
        if (nearest)
        {
            damageMonster(*nearest, 99);  // 主目标：直接电穿（高伤害，为以后多血怪预留）
        }
        _effects.spawn(3, pos, LIGHTNING_RADIUS, 0.3f);  // 雷电劈落特效
        break;
    }
    default:
        break;
    }
}

// 每帧：回蓝、冷却衰减、火球飞行、箭雨落箭、特效动画、HUD 刷新
void MainScene::updateSkills(float delta)
{
#if CG_DEBUG_TOOLS
    _skillResources.advance(delta, GameData::getInstance().manaRegenBonus(),
                            _sandboxInfiniteMana, _sandboxNoSkillCooldown);
#else
    _skillResources.advance(delta, GameData::getInstance().manaRegenBonus(), false, false);
#endif

    _skillHud.tickHint(delta, _aimingSkill >= 0);

    _fireballs.update(delta, [this](const Vec2& target) {
        if (_researchBattle) return;
        const float radiusSquared = FIREBALL_RADIUS * FIREBALL_RADIUS;
        for (auto& monster : _monsterPool)
        {
            if (!monster.active || monster.state == MonsterState::Dead) continue;
            const Vec2 center = monster.node->getPosition() + Vec2(0, monster.bodyR);
            if ((center - target).lengthSquared() < radiusSquared) damageMonster(monster, static_cast<int>(std::ceil(monster.hp)));
        }
        _effects.spawn(0, target, FIREBALL_RADIUS, 0.4f);
    });
    _arrowRain.update(delta, [this](const Vec2& position) {
        const float r2 = ArrowRain::HIT_RADIUS * ArrowRain::HIT_RADIUS;
        for (auto& m : _monsterPool)
        {
            if (!m.active || m.state == MonsterState::Dead)
            {
                continue;
            }
            Vec2 bodyCenter = m.node->getPosition() + Vec2(0, m.bodyR);
            if ((bodyCenter - position).lengthSquared() < r2)
            {
                damageMonster(m, static_cast<int>(std::ceil(m.hp)));
            }
        }
        _effects.spawn(2, position, 0.0f, 0.25f);
    });

    if (_researchBattle) updateResearchBattle(delta);
    _effects.update(delta);
    refreshSkillHUD();
}

void MainScene::refreshSkillHUD()
{
    _skillHud.refresh(_skillResources, _aimingSkill,
                      [this](int index) { return isSkillAvailable(static_cast<SkillId>(index)); });
}

void MainScene::onTouchesBegan(const std::vector<ax::Touch*>& touches, ax::Event* event)
{
    if (_battleSettings.isVisible())
    {
        for (auto* touch : touches)
        {
            const Vec2 point = touch->getLocation();
            switch (_battleSettings.actionAt(point))
            {
            case BattleSettingsPanel::Action::Continue:
                closeBattleSettings();
                break;
            case BattleSettingsPanel::Action::City:
                returnHome();
                break;
            case BattleSettingsPanel::Action::Restart:
                _battleSettings.hide();
                restartRun();
                AXLOGI("[Battle] run restarted from battle settings: mode={}", _mode->id);
                break;
            case BattleSettingsPanel::Action::None:
                continue;
            }
            break;
        }
        return;
    }
    if (_gameState == GameState::update)
    {
        for (auto* touch : touches)
        {
            if (_battleSettings.buttonContains(touch->getLocation()))
            {
                openBattleSettings();
                return;
            }
        }
    }
    if ((_upgradePanel && _upgradePanel->isVisible()) ||
        (_choicePanel && _choicePanel->isVisible()) ||
        (_modeSelectPanel && _modeSelectPanel->isVisible())
#if CG_DEBUG_TOOLS
        || (_developmentMenuPanel && _developmentMenuPanel->isVisible())
#endif
        || (_roguelikeMenuPanel && _roguelikeMenuPanel->isVisible())
    )
    {
        return;  // 模态面板由 UI 系统处理，触摸不能穿透到战场
    }
    if (isCampaignCityMenuOpen())
    {
        if (!_campaignTransitioning)
        {
            for (auto* touch : touches)
            {
                if (_campaignMenuPanel->handleCityTouch(touch->getLocation())) break;
            }
        }
        return;
    }
    // 结算与升级页都是模态界面，不能穿透到射箭/技能。
    if (_settlementView.isVisible())
    {
        if (_upgradePanel->isVisible())
        {
            return;  // UpgradePanel 内的 ui::Button / ScrollView 自己处理触摸
        }
        for (auto&& t : touches)
        {
            switch (_settlementView.actionAt(t->getLocation()))
            {
            case SettlementView::Action::Next:
                ++_levelIndex;
                restartRun();
                break;
            case SettlementView::Action::Restart:
                restartRun();
                break;
            case SettlementView::Action::Home:
                AXLOGI("[ModeNavigation] settlement home requested");
                showCurrentModeMenu();
                break;
            case SettlementView::Action::None:
                continue;
            }
            break;
        }
        return;
    }
    // 技能热区优先于战场手势和射箭。
    for (auto&& t : touches)
    {
        // 技能按钮（正式玩法 UI）：按下只进/退瞄准模式，不显示范围圈
        const int skillButton = _skillHud.buttonAt(t->getLocation());
        if (skillButton >= 0)
        {
            stopContinuousFire();
            tryAimSkill(skillButton);
            return;
        }
        const Vec2 point = t->getLocation();
        if (_gameState == GameState::update && isCombatHudPoint(point))
        {
            return;
        }
        if (_gameState == GameState::update && _combatHud.wallMeterRect().containsPoint(point))
        {
            if (touches.size() == 1) returnHome();
            return;
        }
        // 瞄准模式下在战场【按下】：范围圈出现并开始跟随（拖动调整，抬起释放）
        if (_aimingSkill >= 0)
        {
            _aimDragging = true;
            updateAimIndicator(t->getLocation());
            return;
        }
    }

    // 瞄准模式下的战场按下已在上面处理（显示范围圈），释放由 onTouchesEnded 结算
    if (!touches.empty())
    {
        // 按下立即射第一轮；保持按住时由 update() 按原有射速持续射击。
        // Touch 位置是世界坐标，拖动时会持续更新，因此也支持按住扫射转向。
        beginContinuousFire(touches.front());
    }
}

void MainScene::onTouchesMoved(const std::vector<ax::Touch*>& touches, ax::Event* event)
{
    if (_battleSettings.isVisible() || _settlementView.isVisible() || (_upgradePanel && _upgradePanel->isVisible()) ||
        (_choicePanel && _choicePanel->isVisible()) ||
        (_modeSelectPanel && _modeSelectPanel->isVisible())
#if CG_DEBUG_TOOLS
        || (_developmentMenuPanel && _developmentMenuPanel->isVisible())
#endif
        || isCampaignCityMenuOpen()
        || (_roguelikeMenuPanel && _roguelikeMenuPanel->isVisible())
    )
    {
        return;
    }
    // 技能瞄准拖动：范围指示圈跟随手指（只有"战场上按下后"才进入这个状态）
    if (_aimingSkill >= 0 && _aimDragging && !touches.empty())
    {
        const Vec2 point = touches[0]->getLocation();
        if (!_combatHud.wallMeterRect().containsPoint(point) && !isCombatHudPoint(point))
            updateAimIndicator(point);
        return;
    }
    if (_continuousFire.active())
    {
        for (auto&& t : touches)
        {
            if (t->getID() == _continuousFire.touchId())
            {
                if (_combatHud.wallMeterRect().containsPoint(t->getLocation()) ||
                    isCombatHudPoint(t->getLocation()))
                {
                    stopContinuousFire(t->getID());
                    break;
                }
                _continuousFire.move(t->getID(), t->getLocation());
                break;
            }
        }
    }
}

void MainScene::onTouchesEnded(const std::vector<ax::Touch*>& touches, ax::Event* event)
{
    for (auto&& t : touches)
    {
        stopContinuousFire(t->getID());
    }
    if (_battleSettings.isVisible() || _settlementView.isVisible() || (_upgradePanel && _upgradePanel->isVisible()) ||
        (_choicePanel && _choicePanel->isVisible()) ||
        (_modeSelectPanel && _modeSelectPanel->isVisible())
#if CG_DEBUG_TOOLS
        || (_developmentMenuPanel && _developmentMenuPanel->isVisible())
#endif
        || isCampaignCityMenuOpen()
        || (_roguelikeMenuPanel && _roguelikeMenuPanel->isVisible())
    )
    {
        return;
    }
    // 技能释放：战场上抬起手指 = 在抬起处释放
    if (_aimingSkill >= 0 && _aimDragging && !touches.empty())
    {
        _aimDragging = false;
        const Vec2 point = touches[0]->getLocation();
        if (_combatHud.wallMeterRect().containsPoint(point) || isCombatHudPoint(point))
        {
            _skillHud.hideIndicator();
            return;
        }
        castSkill(point);
    }
}

void MainScene::onTouchesCancelled(const std::vector<ax::Touch*>& touches, ax::Event* event)
{
    for (auto&& t : touches)
    {
        stopContinuousFire(t->getID());
    }
    if (_aimDragging)
    {
        _aimDragging = false;
        _skillHud.hideIndicator();
    }
}

void MainScene::onKeyPressed(ax::EventKeyboard::KeyCode code, ax::Event* event)
{
    if (_battleSettings.isVisible()) return;
#if CG_DEBUG_TOOLS
    if ((_upgradePanel && _upgradePanel->isVisible()) ||
        (_choicePanel && _choicePanel->isVisible()) ||
        (_modeSelectPanel && _modeSelectPanel->isVisible()) ||
        (_developmentMenuPanel && _developmentMenuPanel->isVisible()) ||
        isCampaignCityMenuOpen() ||
        (_roguelikeMenuPanel && _roguelikeMenuPanel->isVisible()))
    {
        return;
    }
    // 桌面调试键：R 重开、Q/E 跳波、U 预览升级页。侧视角已暂时关闭，不再有 1/2 切视角。
    if (code == EventKeyboard::KeyCode::KEY_R)
    {
        restartRun();
    }
    else if (code == EventKeyboard::KeyCode::KEY_Q)
    {
        gotoWave(-1);
    }
    else if (code == EventKeyboard::KeyCode::KEY_E)
    {
        gotoWave(1);
    }
    else if (code == EventKeyboard::KeyCode::KEY_U && !_settlementView.isVisible())
    {
        sandboxOpenUpgradePreview();
    }
    else if (code >= EventKeyboard::KeyCode::KEY_3 && code <= EventKeyboard::KeyCode::KEY_6)
    {
        tryAimSkill(static_cast<int>(code) - static_cast<int>(EventKeyboard::KeyCode::KEY_3));
    }
#endif
}

void MainScene::onKeyReleased(ax::EventKeyboard::KeyCode code, ax::Event* event)
{
}

void MainScene::update(float delta)
{
    switch (_gameState)
    {
    case GameState::init:
    {
        _gameState = GameState::update;
        break;
    }

    case GameState::update:
    {
        // 横竖屏/窗口缩放自适应：可见尺寸变了就重排战场（每帧一次比较，开销可忽略）
        // 微信端将来由 wx.onWindowResize 触发的也是同一条路径
        const auto& vs = _director->getVisibleSize();
        if (vs.width != _lastVisibleSize.width || vs.height != _lastVisibleSize.height)
        {
            buildBattlefield();
        }

        // 关卡变化：横幅淡出、开战前停顿、挑战计时。停顿期间不出怪，让玩家看清规则。
        updateLevelModifiers(delta);
        // 波次管理：JSON 数据驱动出怪（取代写死的固定间隔）
        if (_briefingHold <= 0.0f) updateWaves(delta);

        // 射箭冷却每帧衰减；沙盒“射箭无冷却”只在开发构建存在。
#if CG_DEBUG_TOOLS
        _archer.advanceCooldown(delta, _sandboxNoFireCooldown);
#else
        _archer.advanceCooldown(delta, false);
#endif
        _archer.refreshLoaded(currentCombatStats());
        if (_continuousFire.active())
        {
            _archer.fireAt(_continuousFire.target(), currentCombatStats());
        }

        // 游戏主循环：怪物移动、箭矢飞行、敌方弹丸、技能系统都在这里驱动
        updateMonsters(delta);
        _archer.updateProjectiles(delta,
                                  Rect(_director->getVisibleOrigin(), _director->getVisibleSize()),
                                  [this](const PlayerArcher::ArrowHit& arrow) {
                                      return hitMonsterWithArrow(arrow);
                                  });
        _enemyBolts.update(delta, [this](int damage, MonsterInstanceId source) { damageWall(damage, source); });
        updateSkills(delta);  // M1：回蓝/冷却/火球弹道/箭雨/特效
        updateCoinPickups(delta);
        break;
    }

    case GameState::pause:
    {
        // 三选一暂停战斗，但窗口旋转/缩放仍需重排模态界面。
        const auto& vs = _director->getVisibleSize();
        if (vs.width != _lastVisibleSize.width || vs.height != _lastVisibleSize.height)
        {
            buildBattlefield();
        }
        updateCoinPickups(delta);
        break;
    }
    case GameState::menu1:
    case GameState::menu2:
    {
        const auto& vs = _director->getVisibleSize();
        if (vs.width != _lastVisibleSize.width || vs.height != _lastVisibleSize.height)
        {
            buildBattlefield();
        }
        break;
    }

    case GameState::end:
    {
        // 结算层显示期间仍要响应旋转/窗口缩放，但 settlementVisible 会阻止重播波次。
        const auto& vs = _director->getVisibleSize();
        if (vs.width != _lastVisibleSize.width || vs.height != _lastVisibleSize.height)
        {
            buildBattlefield();
        }
        break;
    }

    }  // switch
    refreshCombatHUD();
}

MainScene::MainScene()
{
    _sceneID = ++s_sceneID;
}

MainScene::~MainScene()
{
    if (_touchListener)
        _eventDispatcher->removeEventListener(_touchListener);
    if (_keyboardListener)
        _eventDispatcher->removeEventListener(_keyboardListener);
    _sceneID = -1;
}

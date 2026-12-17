#include "UI/CombatHud.h"

#include "UI/BattleHudLayout.h"
#include "UI/HudBar.h"

#include <algorithm>
#include <cmath>

using namespace ax;

namespace
{
constexpr float BOSS_BAR_WIDTH = 480.0f;
constexpr float BOSS_BAR_HEIGHT = 28.0f;
constexpr float HEALTH_LABEL_OFFSET_Y = -1.0f;
}  // namespace

void CombatHud::init(Scene* scene)
{
    _wallBar = HudBar::create({Color4F(0.04f, 0.06f, 0.08f, 0.88f), Color4F(0.80f, 0.86f, 0.90f, 0.95f), 2.0f, 0.0f});
    scene->addChild(_wallBar, 6);
    // 带描边的系统字体标签不能用 SHRINK：macOS 上描边和填充是分两次画的，SHRINK 只把填充缩小，描边还是原字号，
    // 两层对不齐就会在文字中间多出一团黑色重影。字号直接取放得下的值，框比文字高一点，描边不会被裁掉。
    _wallLabel = Label::createWithSystemFont("", "Arial", 11);
    _wallLabel->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
    _wallLabel->setTextColor(Color4B::WHITE);
    _wallLabel->enableOutline(Color4B(0, 0, 0, 220), 1);
    scene->addChild(_wallLabel, 6);

    _bossBar = HudBar::create({Color4F(0.05f, 0.03f, 0.06f, 0.92f), Color4F(1.0f, 0.72f, 0.76f, 0.96f), 2.5f, 0.0f});
    scene->addChild(_bossBar, 6);
    _bossLabel = Label::createWithSystemFont("", "Arial", 25);
    _bossLabel->setTextColor(Color4B(255, 222, 224, 255));
    scene->addChild(_bossLabel, 6);

    _wallBar->setVisible(false);
    _wallLabel->setVisible(false);
    _bossBar->setVisible(false);
    _bossLabel->setVisible(false);
    AXLOGI("[CombatCore] health HUD initialized");
}

void CombatHud::layout(const Vec2& origin, const Size& visibleSize,
                       const std::array<Rect, 2>& supplyRects)
{
    const float centerX = origin.x + visibleSize.width * 0.5f;
    const float edge = battle_hud_layout::edge(visibleSize);
    const float wallW = battle_hud_layout::meterWidth(visibleSize);
    const float bossW = std::min(BOSS_BAR_WIDTH, visibleSize.width * 0.68f);
    const float hudCenterY = origin.y + battle_hud_layout::bandCenter(visibleSize);
    const float wallY = hudCenterY + battle_hud_layout::METER_GAP * 0.5f;
    const float bossY = origin.y + visibleSize.height - 135.0f;
    _wallRect = Rect(origin.x + edge, wallY, wallW, battle_hud_layout::METER_HEIGHT);
    _bossRect = Rect(centerX - bossW * 0.5f, bossY, bossW, BOSS_BAR_HEIGHT);
    _wallBar->setPosition(_wallRect.origin);
    _wallBar->setBarSize(_wallRect.size);
    _bossBar->setPosition(_bossRect.origin);
    _bossBar->setBarSize(_bossRect.size);
    _wallLabel->setDimensions(wallW - 4.0f, battle_hud_layout::METER_HEIGHT + 4.0f);
    _wallLabel->setPosition(Vec2(_wallRect.getMidX(), wallY + battle_hud_layout::METER_HEIGHT * 0.5f +
                                                     HEALTH_LABEL_OFFSET_Y));
    _bossLabel->setPosition(Vec2(centerX, bossY + 38.0f));

    const float controlDepth = castle_world_layout::obliqueWallTop(visibleSize);
    _wallMeterRect = Rect(origin.x, origin.y, visibleSize.width, controlDepth);
    _coinRect = supplyRects[0];
    _crystalRect = supplyRects[1];
}

bool CombatHud::containsPoint(const Vec2& point, const Rect& manaBar) const
{
    return _coinRect.containsPoint(point) || _crystalRect.containsPoint(point) ||
           _wallRect.containsPoint(point) || manaBar.containsPoint(point);
}

void CombatHud::refresh(bool visible, int wallHealth, int wallMaximum, const BossHealthSummary& boss)
{
    if (!_wallBar || !_bossBar)
        return;
    _wallBar->setVisible(visible);
    _wallLabel->setVisible(visible);
    if (visible)
    {
        const float ratio = std::clamp(static_cast<float>(wallHealth) /
                                           static_cast<float>(std::max(1, wallMaximum)),
                                       0.0f, 1.0f);
        const Color4F fill = ratio > 0.55f ? Color4F(0.24f, 0.78f, 0.42f, 0.96f)
                             : ratio > 0.25f ? Color4F(0.92f, 0.68f, 0.20f, 0.96f)
                                             : Color4F(0.90f, 0.25f, 0.20f, 0.96f);
        _wallBar->setFill(ratio, fill);
        if (wallHealth != _wallHealthShown || wallMaximum != _wallMaximumShown)
        {
            _wallLabel->setString(StringUtils::format("%d / %d", wallHealth, wallMaximum));
            _wallHealthShown = wallHealth;
            _wallMaximumShown = wallMaximum;
        }
    }

    const bool bossVisible = visible && boss.count > 0 && boss.maximum > 0;
    _bossBar->setVisible(bossVisible);
    _bossLabel->setVisible(bossVisible);
    if (bossVisible)
    {
        const float ratio = std::clamp(boss.current / boss.maximum, 0.0f, 1.0f);
        _bossBar->setFill(ratio, Color4F(0.78f, 0.16f, 0.26f, 0.98f));
        // 文字用 %.0f 取整显示，取整后的数字没变就不重排文字。
        const int current = static_cast<int>(std::nearbyint(boss.current));
        const int maximum = static_cast<int>(std::nearbyint(boss.maximum));
        if (boss.count != _bossCountShown || current != _bossCurrentShown || maximum != _bossMaximumShown)
        {
            _bossLabel->setString(
                boss.count > 1 ? StringUtils::format("BOSS x%d  %d / %d", boss.count, current, maximum)
                               : StringUtils::format("BOSS  %d / %d", current, maximum));
            _bossCountShown = boss.count;
            _bossCurrentShown = current;
            _bossMaximumShown = maximum;
        }
    }
}

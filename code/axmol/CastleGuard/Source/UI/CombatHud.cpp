#include "UI/CombatHud.h"

#include "UI/BattleHudLayout.h"

#include <algorithm>

using namespace ax;

namespace
{
constexpr float BOSS_BAR_WIDTH = 480.0f;
constexpr float BOSS_BAR_HEIGHT = 28.0f;
constexpr float HEALTH_LABEL_OFFSET_Y = -1.0f;
}  // namespace

void CombatHud::init(Scene* scene)
{
    _wallBar = DrawNode::create();
    scene->addChild(_wallBar, 6);
    _wallLabel = Label::createWithSystemFont("", "Arial", 12);
    _wallLabel->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
    _wallLabel->setOverflow(Label::Overflow::SHRINK);
    _wallLabel->setTextColor(Color4B::WHITE);
    _wallLabel->enableOutline(Color4B(0, 0, 0, 220), 1);
    scene->addChild(_wallLabel, 6);

    _bossBar = DrawNode::create();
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

void CombatHud::layout(const Vec2& origin, const Size& visibleSize, bool oblique,
                       const std::array<Rect, 2>& supplyRects)
{
    const float centerX = origin.x + visibleSize.width * 0.5f;
    const float edge = battle_hud_layout::edge(visibleSize);
    const float wallW = battle_hud_layout::meterWidth(visibleSize);
    const float bossW = std::min(BOSS_BAR_WIDTH, visibleSize.width * 0.68f);
    const float hudCenterY = origin.y + battle_hud_layout::bandCenter(visibleSize, oblique);
    const float wallY = hudCenterY + battle_hud_layout::METER_GAP * 0.5f;
    const float bossY = origin.y + visibleSize.height - 135.0f;
    _wallRect = Rect(origin.x + edge, wallY, wallW, battle_hud_layout::METER_HEIGHT);
    _bossRect = Rect(centerX - bossW * 0.5f, bossY, bossW, BOSS_BAR_HEIGHT);
    _wallLabel->setDimensions(wallW - 4.0f, battle_hud_layout::METER_HEIGHT - 4.0f);
    _wallLabel->setPosition(Vec2(_wallRect.getMidX(), wallY + battle_hud_layout::METER_HEIGHT * 0.5f +
                                                     HEALTH_LABEL_OFFSET_Y));
    _bossLabel->setPosition(Vec2(centerX, bossY + 38.0f));

    const float controlDepth = oblique ? castle_world_layout::obliqueWallTop(visibleSize) : 76.0f;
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
        const Vec2 min = _wallRect.origin;
        const Vec2 max(min.x + _wallRect.size.width, min.y + _wallRect.size.height);
        _wallBar->clear();
        _wallBar->drawSolidRect(min, max, Color4F(0.04f, 0.06f, 0.08f, 0.88f));
        _wallBar->drawSolidRect(min, Vec2(min.x + _wallRect.size.width * ratio, max.y), fill);
        _wallBar->drawRect(min, max, Color4F(0.80f, 0.86f, 0.90f, 0.95f), 2.0f);
        _wallLabel->setString(StringUtils::format("%d / %d", wallHealth, wallMaximum));
    }

    const bool bossVisible = visible && boss.count > 0 && boss.maximum > 0;
    _bossBar->setVisible(bossVisible);
    _bossLabel->setVisible(bossVisible);
    if (bossVisible)
    {
        const float ratio = std::clamp(boss.current / boss.maximum, 0.0f, 1.0f);
        const Vec2 min = _bossRect.origin;
        const Vec2 max(min.x + _bossRect.size.width, min.y + _bossRect.size.height);
        _bossBar->clear();
        _bossBar->drawSolidRect(min, max, Color4F(0.05f, 0.03f, 0.06f, 0.92f));
        _bossBar->drawSolidRect(min, Vec2(min.x + _bossRect.size.width * ratio, max.y),
                                Color4F(0.78f, 0.16f, 0.26f, 0.98f));
        _bossBar->drawRect(min, max, Color4F(1.0f, 0.72f, 0.76f, 0.96f), 2.5f);
        _bossLabel->setString(
            boss.count > 1 ? StringUtils::format("BOSS x%d  %.0f / %.0f", boss.count, boss.current, boss.maximum)
                           : StringUtils::format("BOSS  %.0f / %.0f", boss.current, boss.maximum));
    }
}

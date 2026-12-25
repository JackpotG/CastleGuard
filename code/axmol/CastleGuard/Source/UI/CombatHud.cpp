#include "UI/CombatHud.h"

#include "UI/BattleHudLayout.h"
#include "UI/HudBar.h"
#include "UI/NumberView.h"
#include "UI/KingdomArt.h"

#include <algorithm>
#include <cmath>

using namespace ax;

namespace
{
constexpr float BOSS_BAR_WIDTH = 332.0f;
constexpr float BOSS_BAR_HEIGHT = 30.0f;
constexpr float HEALTH_LABEL_OFFSET_Y = -1.0f;
}  // namespace

void CombatHud::init(Scene* scene)
{
    _header = Node::create();
    scene->addChild(_header, 7);
    KingdomArt::place(_header, "crest", 46, -50);
    KingdomArt::place(_header, "stage", 360, -39);
    _stage = KingdomArt::label(_header, "", 360, -39, 24);
    _waves = DrawNode::create();
    _waves->setPosition(360, -70);
    _header->addChild(_waves, 1);
    _header->setVisible(false);
    _wallBar = HudBar::create({Color4F(.13f, .13f, .19f, .95f), Color4F(.73f, .52f, .25f, .9f), 1.5f, 0.f, true});
    scene->addChild(_wallBar, 6);
    _wallLabel = NumberView::create(NumberView::Style::WallHealth);
    scene->addChild(_wallLabel, 6);

    _bossBar = HudBar::create({Color4F(.11f, .07f, .11f, .96f), Color4F(.91f, .70f, .39f, 1.f), 2.f, 1.f, true});
    _header->addChild(_bossBar, 1);
    _bossBar->setPosition(360.f - BOSS_BAR_WIDTH * .5f, -148.f);
    _bossBar->setBarSize({BOSS_BAR_WIDTH, BOSS_BAR_HEIGHT});
    _bossLabel = KingdomArt::label(_bossBar, "", BOSS_BAR_WIDTH * .5f, BOSS_BAR_HEIGHT * .5f, 20,
                                   Color4B(255, 236, 195, 255), 3);

    _wallBar->setVisible(false);
    _wallLabel->setVisible(false);
    _bossBar->setVisible(false);
    AXLOGI("[CombatCore] health HUD initialized");
}

void CombatHud::layout(const Vec2& origin, const Size& visibleSize,
                       const std::array<Rect, 2>& supplyRects)
{
    const float top = origin.y + visibleSize.height;
    const float scale = battle_hud_layout::headerScale(visibleSize);
    const float left = origin.x + (visibleSize.width - 720.f * scale) * .5f;
    _header->setPosition(left, top);
    _header->setScale(scale);
    _stageRect = Rect(left + 260 * scale, top - 80 * scale, 200 * scale, 63 * scale);
    _crestRect = Rect(left + 15 * scale, top - 85 * scale, 60 * scale, 66 * scale);
    _wallRect = battle_hud_layout::meter(Rect(origin, visibleSize), false);
    _wallBar->setPosition(_wallRect.origin);
    _wallBar->setBarSize(_wallRect.size);
    _wallLabel->setScale(scale * battle_hud_layout::NUMBER_SCALE);
    _wallLabel->setMaxWidth(86);
    _wallLabel->setPosition(_wallRect.getMidX(), _wallRect.getMidY() + HEALTH_LABEL_OFFSET_Y * scale);

    const float controlDepth = castle_world_layout::obliqueWallTop(visibleSize);
    _wallMeterRect = Rect(origin.x, origin.y, visibleSize.width, controlDepth);
    _coinRect = supplyRects[0];
    _crystalRect = supplyRects[1];
}

bool CombatHud::containsPoint(const Vec2& point, const Rect& manaBar) const
{
    return _stageRect.containsPoint(point) || _crestRect.containsPoint(point) ||
           _coinRect.containsPoint(point) || _crystalRect.containsPoint(point) ||
           _wallRect.containsPoint(point) || manaBar.containsPoint(point);
}

void CombatHud::setStage(const std::string& title)
{
    KingdomArt::fit(_stage, title, 140);
}

void CombatHud::setWave(int index, int total)
{
    if (index == _wave && total == _waveCount) return;
    _wave = index;
    _waveCount = total;
    _waves->clear();
    if (total < 1) return;
    // 超长关卡按比例点亮。段数取上限，避免覆盖左右区域。
    const int dots = std::min(total, 12);
    const float spacing = std::min(16.f, 155.f / dots);
    const int lit = 1 + index * dots / total;
    for (int i = 0; i < dots; ++i)
    {
        Vec2 p((i - (dots - 1) * .5f) * spacing, 0);
        _waves->drawSolidCircle(p, 5.5f, 0, 16, Color4F(.16f, .14f, .15f, .94f));
        if (i < lit) _waves->drawSolidCircle(p, 3.9f, 0, 16, Color4F(1.f, .8f, .38f, 1));
    }
}

void CombatHud::refresh(bool visible, int wallHealth, int wallMaximum, const BossHealthSummary& boss)
{
    if (!_wallBar || !_bossBar)
        return;
    _header->setVisible(visible);
    _wallBar->setVisible(visible);
    _wallLabel->setVisible(visible);
    if (visible)
    {
        const float ratio = std::clamp(static_cast<float>(wallHealth) /
                                           static_cast<float>(std::max(1, wallMaximum)),
                                       0.0f, 1.0f);
        const Color4F fill = ratio > 0.55f ? Color4F(0.16f, 0.71f, 0.50f, 0.98f)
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
    if (bossVisible)
    {
        const float ratio = std::clamp(boss.current / boss.maximum, 0.0f, 1.0f);
        _bossBar->setFill(ratio, Color4F(.62f, .12f, .20f, .98f));
        // 文字用 %.0f 取整显示，取整后的数字没变就不重排文字。
        const int current = static_cast<int>(std::nearbyint(boss.current));
        const int maximum = static_cast<int>(std::nearbyint(boss.maximum));
        if (boss.count != _bossCountShown || current != _bossCurrentShown || maximum != _bossMaximumShown ||
            _bossNameShown != boss.name)
        {
            _bossNameShown = boss.name;
            const auto caption = boss.count > 1 ? StringUtils::format("首领 × %d", boss.count) : _bossNameShown;
            KingdomArt::fit(_bossLabel, caption + StringUtils::format("    %d / %d", current, maximum), BOSS_BAR_WIDTH - 20.f);
            _bossCountShown = boss.count;
            _bossCurrentShown = current;
            _bossMaximumShown = maximum;
        }
    }
}

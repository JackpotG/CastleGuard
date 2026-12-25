#include "UI/SkillButtonView.h"

#include "UI/HudFrames.h"
#include "UI/KingdomArt.h"
#include "UI/IconFrames.h"
#include "UI/IconView.h"

#include <algorithm>

using namespace ax;

namespace
{
constexpr float DISC_RADIUS = SkillButtonView::SIZE * 0.45f;
constexpr float SHADE_RADIUS = SkillButtonView::SIZE * 0.44f;
const Color4F BASE_COLOR(0.13f, 0.19f, 0.21f, 0.86f);
const Color4F LOCKED_SHADE(0.0f, 0.0f, 0.0f, 0.30f);
const Color4F COOLDOWN_SHADE(0.0f, 0.0f, 0.0f, 0.60f);
const Color4F TICK_COLOR(0.88f, 0.90f, 0.85f, 0.95f);
const Vec2 LOCK_BADGE_OFFSET(16.0f, -15.0f);
}  // namespace

SkillButtonView* SkillButtonView::create(const Color4F& runeColor)
{
    auto* view = new SkillButtonView();
    if (view->init(runeColor))
    {
        view->autorelease();
        return view;
    }
    delete view;
    return nullptr;
}

bool SkillButtonView::init(const Color4F& runeColor)
{
    if (!Node::init())
        return false;
    setContentSize({SIZE, SIZE});
    setAnchorPoint({.5f, .5f});
    const Vec2 center(SIZE * 0.5f, SIZE * 0.5f);

    auto* base = IconView::create();
    base->setPosition(center);
    base->show(HudFrames::DISC, DISC_RADIUS, BASE_COLOR);
    addChild(base, 0);

    auto* ring = IconView::create();
    ring->setPosition(center);
    ring->show(HudFrames::SKILL_RING, 0.0f, runeColor);
    addChild(ring, 1);

    _glyph = IconView::createCircular(HudArt::SKILL_INNER_RADIUS);
    _glyph->setPosition(center);
    _glyph->setVisible(false);
    addChild(_glyph, 0);

    _shade = IconView::create();
    _shade->setPosition(center);
    _shade->show(HudFrames::DISC, SHADE_RADIUS, LOCKED_SHADE);
    _shade->setVisible(false);
    addChild(_shade, 2);

    _lockBadge = IconView::create();
    _lockBadge->setPosition(center + LOCK_BADGE_OFFSET);
    _lockBadge->show(HudFrames::LOCK_BADGE);
    _lockBadge->setVisible(false);
    addChild(_lockBadge, 2);

    // 刻度一次建齐，只改显隐；第 i 道顺时针转 i × 15°，第 0 道在正上方。
    for (int mark = 0; mark < TICK_COUNT; ++mark)
    {
        auto* tick = IconView::create();
        tick->setPosition(center);
        tick->setRotation(mark * (360.0f / TICK_COUNT));
        tick->show(HudFrames::SKILL_TICK, 0.0f, TICK_COLOR);
        tick->setVisible(false);
        addChild(tick, 2);
        _ticks[mark] = tick;
    }

    _seconds = Label::createWithSystemFont("", "Arial", 22);
    _seconds->setPosition(center);
    addChild(_seconds, 3);
    return true;
}

void SkillButtonView::setGlyph(const std::string& frame)
{
    // 基础元素沿用城墙稿的圆形符文。进阶和自配法术仍使用各自的工坊图标。
    const char* rune = frame == IconFrames::progression("fireball") ? "rune-0" :
                       frame == IconFrames::progression("glacial_spike") ? "rune-1" :
                       frame == IconFrames::progression("lightning_strike") ? "rune-2" : nullptr;
    if (rune)
    {
        if (!_rune) _rune = KingdomArt::place(this, rune, SIZE * .5f, SIZE * .5f, 1);
        else KingdomArt::frame(_rune, rune);
        _rune->setScale(SIZE / 118.f);
    }
    else if (_rune) _rune->setVisible(false);
    if (rune || frame.empty()) _glyph->setVisible(false);
    else _glyph->show(frame, HudArt::SKILL_GLYPH_RADIUS);
    _glyphFrame = frame;
}

void SkillButtonView::enter(Mode mode)
{
    if (mode == _mode)
        return;
    _mode = mode;
    _marks = -1;
    _secondsShown = -1;
    _shade->setVisible(mode != Mode::Ready);
    _lockBadge->setVisible(mode == Mode::Locked);
    for (auto* tick : _ticks)
        tick->setVisible(false);
    _seconds->setString("");
}

void SkillButtonView::showReady()
{
    enter(Mode::Ready);
}

void SkillButtonView::showLocked()
{
    if (_mode != Mode::Locked)
        _shade->show(HudFrames::DISC, SHADE_RADIUS, LOCKED_SHADE);
    enter(Mode::Locked);
}

void SkillButtonView::showCooldown(float remaining, float duration)
{
    if (_mode != Mode::Cooldown)
        _shade->show(HudFrames::DISC, SHADE_RADIUS, COOLDOWN_SHADE);
    enter(Mode::Cooldown);

    const int marks = std::clamp(static_cast<int>(TICK_COUNT * remaining / std::max(duration, 0.001f)), 0, TICK_COUNT);
    if (marks != _marks)
    {
        for (int mark = 0; mark < TICK_COUNT; ++mark)
            _ticks[mark]->setVisible(mark < marks);
        _marks = marks;
    }
    const int seconds = static_cast<int>(remaining) + 1;
    if (seconds != _secondsShown)
    {
        _seconds->setString(StringUtils::format("%d", seconds));
        _secondsShown = seconds;
    }
}

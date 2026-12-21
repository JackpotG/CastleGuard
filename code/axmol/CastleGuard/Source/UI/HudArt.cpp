#include "UI/HudArt.h"

using namespace ax;

namespace HudArt
{
namespace
{
constexpr float DISC_REFERENCE = 24.0f;
constexpr float DISC_HALF = 26.0f;
constexpr float TICK_HALF = 5.0f;
constexpr float BADGE_HALF = 13.0f;
constexpr float BOLT_HALF = 24.0f;
}  // namespace

void drawDisc(DrawNode* art, float radius, const Color4F& tint)
{
    art->drawSolidCircle(Vec2::ZERO, radius, 0.0f, 36, tint);
}

void drawSkillRing(DrawNode* art, const Color4F& tint)
{
    const float s = SKILL_BUTTON_SIZE;
    art->drawCircle(Vec2::ZERO, s * 0.44f, 0.0f, 28, false, tint, 2.5f);
    art->drawCircle(Vec2::ZERO, SKILL_INNER_RADIUS, 0.0f, 28, false, Color4F(tint.r, tint.g, tint.b, tint.a * 0.45f), 1.0f);
    for (int mark = 0; mark < 8; ++mark)
    {
        const float angle = mark * 0.785398f;
        const Vec2 dir(cosf(angle), sinf(angle));
        art->drawLine(dir * (s * 0.36f), dir * (s * 0.42f), tint, 2.0f);
    }
}

void drawSkillTick(DrawNode* art, const Color4F& tint)
{
    // 原来的刻度是从半径 0.39s 到 0.46s 的一小段粗线，这里把它放在图形中心，长度 0.07s。
    const float half = SKILL_BUTTON_SIZE * 0.035f;
    art->drawLine(Vec2(0.0f, -half), Vec2(0.0f, half), tint, 2.0f);
}

void drawLockBadge(DrawNode* art)
{
    const Color4F lock(0.82f, 0.86f, 0.83f, 1.0f);
    art->drawSolidCircle(Vec2::ZERO, 10.0f, 0.0f, 20, Color4F(0.13f, 0.19f, 0.21f, 0.95f));
    art->drawLine(Vec2(-4.0f, 0.0f), Vec2(-4.0f, 5.0f), lock, 2.0f);
    art->drawLine(Vec2(-4.0f, 5.0f), Vec2(4.0f, 5.0f), lock, 2.0f);
    art->drawLine(Vec2(4.0f, 5.0f), Vec2(4.0f, 0.0f), lock, 2.0f);
    art->drawSolidRect(Vec2(-6.0f, -7.0f), Vec2(6.0f, 0.0f), lock);
    art->drawSolidCircle(Vec2(0.0f, -4.0f), 1.0f, 0.0f, 8, Color4F(0.17f, 0.22f, 0.23f, 1.0f));
}

void drawMagicBolt(DrawNode* art)
{
    art->drawSegment(Vec2(-17.0f, 0.0f), Vec2::ZERO, 4.0f, Color4F(0.53f, 0.42f, 1.0f, 0.42f));
    art->drawSolidCircle(Vec2::ZERO, 5.0f, 0.0f, 12, Color4F(0.48f, 0.83f, 1.0f, 1.0f));
    art->drawSolidCircle(Vec2::ZERO, 2.5f, 0.0f, 12, Color4F(0.94f, 0.98f, 1.0f, 1.0f));
}

std::vector<IconSheet::Entry> sheetEntries()
{
    std::vector<IconSheet::Entry> result;

    IconSheet::Entry disc;
    disc.frame = HudFrames::DISC;
    disc.half = DISC_HALF;
    disc.reference = DISC_REFERENCE;
    disc.tinted = true;
    disc.draw = [](DrawNode* node, const Color4F& tint) { drawDisc(node, DISC_REFERENCE, tint); };
    result.push_back(std::move(disc));

    IconSheet::Entry ring;
    ring.frame = HudFrames::SKILL_RING;
    ring.half = SKILL_RING_HALF;
    ring.tinted = true;
    ring.draw = [](DrawNode* node, const Color4F& tint) { drawSkillRing(node, tint); };
    result.push_back(std::move(ring));

    IconSheet::Entry tick;
    tick.frame = HudFrames::SKILL_TICK;
    tick.half = TICK_HALF;
    tick.tinted = true;
    tick.draw = [](DrawNode* node, const Color4F& tint) { drawSkillTick(node, tint); };
    tick.pivot = Vec2(0.0f, -SKILL_TICK_ORBIT);  // 按钮中心相对刻度中点的位置：旋转刻度就是绕按钮中心转
    result.push_back(std::move(tick));

    IconSheet::Entry badge;
    badge.frame = HudFrames::LOCK_BADGE;
    badge.half = BADGE_HALF;
    badge.draw = [](DrawNode* node, const Color4F&) { drawLockBadge(node); };
    result.push_back(std::move(badge));

    IconSheet::Entry bolt;
    bolt.frame = HudFrames::MAGIC_BOLT;
    bolt.half = BOLT_HALF;
    bolt.draw = [](DrawNode* node, const Color4F&) { drawMagicBolt(node); };
    result.push_back(std::move(bolt));

    return result;
}
}  // namespace HudArt

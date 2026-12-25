#include "Battle/BattleArt.h"

#include "Battle/BattleFrames.h"
#include "Battle/MonsterGuard.h"

#include <cmath>

using namespace ax;

namespace BattleArt
{
namespace
{
constexpr float MONSTER_HALF = 40.0f;  // 格子覆盖身体中心周围 ±40（翼尖最远，约 ±38；抗锯齿边缘再留余量）
constexpr float MARK_HALF = 36.0f;  // 蓄力环最大，外缘实测约 31，再留抗锯齿余量

IconSheet::Entry makeEntry(std::string frame, float half, float reference, Vec2 pivot, float bake,
                           std::function<void(DrawNode*)> art)
{
    IconSheet::Entry entry;
    entry.frame = std::move(frame);
    entry.half = half;
    entry.reference = reference;
    entry.pivot = pivot;
    entry.bake = bake;
    entry.draw = [art = std::move(art)](DrawNode* node, const Color4F&) { art(node); };
    return entry;
}
}  // namespace

// 状态标记当初是 11 的体型半径下的一组图形，再按 bodyR / 11 整体缩放（线宽也跟着缩放）。
// 这里按参考半径 r 等比放大绘制，显示时按 bodyR / r 缩放，得到同样的结果。
void drawSlowMark(DrawNode* art, float r)
{
    const float k = r / MARK_DESIGN_RADIUS;
    art->drawCircle(Vec2::ZERO, (MARK_DESIGN_RADIUS + 5.0f) * k, 0.0f, 20, false, Color4F(0.35f, 0.75f, 1.0f, 0.9f),
                    3.0f * k);
}

void drawStunMark(DrawNode* art, float r)
{
    const float k = r / MARK_DESIGN_RADIUS;
    const Color4F color(1.0f, 0.9f, 0.2f, 1.0f);
    const float high = MARK_DESIGN_RADIUS * 1.4f;  // 原稿坐标 y - 11（身体中心在 11）
    const float mid = MARK_DESIGN_RADIUS * 1.0f;
    const float low = MARK_DESIGN_RADIUS * 0.6f;
    art->drawLine(Vec2(-6 * k, high * k), Vec2(0, mid * k), color, 3.0f * k);
    art->drawLine(Vec2(0, mid * k), Vec2(-4 * k, low * k), color, 3.0f * k);
    art->drawLine(Vec2(6 * k, high * k), Vec2(2 * k, mid * k), color, 3.0f * k);
}

void drawWindupMark(DrawNode* art, float r)
{
    const float k = r / MARK_DESIGN_RADIUS;
    art->drawCircle(Vec2::ZERO, (MARK_DESIGN_RADIUS + 7.0f) * k, 0.0f, 24, false, Color4F(1.0f, 0.65f, 0.15f, 0.95f),
                    3.5f * k);
}

void drawAffixMark(DrawNode* art, EliteAffix affix, float r)
{
    const float k = r / MONSTER_REFERENCE;  // 按参考半径设计，随体型缩放
    switch (affix)
    {
    case EliteAffix::Giant:
    {
        // 厚重的青铜外圈：体型本身也更大，圈让“大”一眼可读
        art->drawCircle(Vec2::ZERO, 21.0f * k, 0.0f, 32, false, Color4F(0.80f, 0.52f, 0.22f, 0.95f), 5.0f * k);
        art->drawCircle(Vec2::ZERO, 21.0f * k, 0.0f, 32, false, Color4F(1.0f, 0.82f, 0.45f, 0.55f), 1.5f * k);
        break;
    }
    case EliteAffix::Swift:
    {
        // 身后三道明亮拖影（怪物向屏幕下方推进，拖影在头顶一侧）
        const Color4F streak(0.60f, 0.95f, 1.0f, 0.95f);
        for (int i = -1; i <= 1; ++i)
        {
            const float x = i * 8.0f * k;
            art->drawLine(Vec2(x, (17.0f + (i == 0 ? 4.0f : 0.0f)) * k), Vec2(x, 31.0f * k), streak, 3.0f * k);
        }
        break;
    }
    case EliteAffix::Regen:
    {
        // 绿色十字加一圈细环：“脉冲”由场景按时间缩放
        const Color4F green(0.35f, 0.92f, 0.45f, 0.95f);
        art->drawCircle(Vec2::ZERO, 20.0f * k, 0.0f, 28, false, Color4F(0.35f, 0.92f, 0.45f, 0.6f), 2.0f * k);
        art->drawLine(Vec2(-5.5f * k, 26.0f * k), Vec2(5.5f * k, 26.0f * k), green, 3.5f * k);
        art->drawLine(Vec2(0.0f, 20.5f * k), Vec2(0.0f, 31.5f * k), green, 3.5f * k);
        break;
    }
    case EliteAffix::Command:
    {
        // 头顶战旗：旗杆立在身体右侧，金色三角旗面
        const Color4F pole(0.55f, 0.38f, 0.20f, 1.0f);
        const Color4F cloth(1.0f, 0.78f, 0.18f, 1.0f);
        art->drawLine(Vec2(12.0f * k, -4.0f * k), Vec2(12.0f * k, 32.0f * k), pole, 3.0f * k);
        art->drawSolidTriangle(Vec2(12.0f * k, 32.0f * k), Vec2(12.0f * k, 21.0f * k), Vec2(25.0f * k, 26.5f * k),
                               cloth, cloth);
        break;
    }
    default:
        break;
    }
}

void drawBow(DrawNode* art)
{
    // 弓身整体下移 22，让它在格子里居中；显示时 pivot 把原点放回武器节点的原点。
    const Vec2 shift(0.0f, -22.0f);
    const Color4F outline(0.16f, 0.09f, 0.04f, 1.0f);
    const Color4F wood(0.72f, 0.40f, 0.14f, 1.0f);
    const Color4F highlight(0.94f, 0.68f, 0.26f, 1.0f);
    const Color4F stringColor(0.88f, 0.90f, 0.86f, 0.95f);
    const Vec2 leftTip = Vec2(-36.0f, 13.0f) + shift;
    const Vec2 leftMid = Vec2(-23.0f, 23.0f) + shift;
    const Vec2 center = Vec2(0.0f, 29.0f) + shift;
    const Vec2 rightMid = Vec2(23.0f, 23.0f) + shift;
    const Vec2 rightTip = Vec2(36.0f, 13.0f) + shift;

    art->drawLine(leftTip, leftMid, outline, 9.0f);
    art->drawLine(leftMid, center, outline, 9.0f);
    art->drawLine(center, rightMid, outline, 9.0f);
    art->drawLine(rightMid, rightTip, outline, 9.0f);
    art->drawLine(leftTip, leftMid, wood, 5.0f);
    art->drawLine(leftMid, center, highlight, 5.0f);
    art->drawLine(center, rightMid, highlight, 5.0f);
    art->drawLine(rightMid, rightTip, wood, 5.0f);
    art->drawLine(leftTip, rightTip, stringColor, 2.0f);
    art->drawSolidRect(Vec2(-5.0f, 23.0f) + shift, Vec2(5.0f, 35.0f) + shift, Color4F(0.24f, 0.14f, 0.07f, 1.0f));
}

void drawArrow(DrawNode* art)
{
    art->drawSolidRect(Vec2(-12, -1.5f), Vec2(8, 1.5f), Color4F(0.85f, 0.72f, 0.40f, 1.0f));
    art->drawSolidTriangle(Vec2(8, 4.5f), Vec2(8, -4.5f), Vec2(18, 0), Color4F(0.92f, 0.90f, 0.85f, 1.0f),
                           Color4F(0.92f, 0.90f, 0.85f, 1.0f));
}

void drawEnemyBolt(DrawNode* art)
{
    art->drawSolidCircle(Vec2::ZERO, 6.0f, 0.0f, 12, Color4F(0.75f, 0.35f, 0.90f, 1.0f));
    art->drawSolidCircle(Vec2::ZERO, 3.0f, 0.0f, 10, Color4F(1.0f, 1.0f, 1.0f, 0.9f));
}

void drawFireball(DrawNode* art)
{
    art->drawSolidCircle(Vec2::ZERO, 11.0f, 0.0f, 14, Color4F(0.95f, 0.40f, 0.08f, 1.0f));
    art->drawSolidCircle(Vec2::ZERO, 5.0f, 0.0f, 10, Color4F(1.0f, 0.88f, 0.40f, 1.0f));
}

void drawFxDisc(DrawNode* art, float radius)
{
    art->drawSolidCircle(Vec2::ZERO, radius, 0.0f, 48, Color4F::WHITE);
}

void drawFxRing(DrawNode* art, float radius, float width)
{
    art->drawCircle(Vec2::ZERO, radius, 0.0f, radius > 80.0f ? 72 : 48, false, Color4F::WHITE, width);
}

// 从高空劈落的锯齿折线：白亮芯 + 黄边双层线。形状原本按半径 R 比例生成，这里按 R = 80 烘焙，
// 显示时按 R / 80 缩放。折线整体下移半个高度让格子居中，落点（pivot）在 (0, -h/2)。
void drawFxLightning(DrawNode* art, float radius)
{
    const float h = radius * 2.6f;
    const Vec2 shift(0.0f, -h * 0.5f);
    const Vec2 p0 = Vec2(0, h) + shift;
    const Vec2 p1 = Vec2(-radius * 0.22f, h * 0.66f) + shift;
    const Vec2 p2 = Vec2(radius * 0.18f, h * 0.33f) + shift;
    const Vec2 p3 = Vec2(0, 0) + shift;
    const Color4F bolt(1.0f, 0.95f, 0.55f, 1.0f);
    art->drawLine(p0, p1, bolt, 7.0f);
    art->drawLine(p1, p2, bolt, 6.0f);
    art->drawLine(p2, p3, bolt, 5.0f);
    art->drawLine(p0, p1, Color4F::WHITE, 3.0f);
    art->drawLine(p1, p2, Color4F::WHITE, 2.5f);
    art->drawLine(p2, p3, Color4F::WHITE, 2.0f);
}

void drawFxStreak(DrawNode* art)
{
    // 底端在原点、向上 120；下移 60 居中，pivot 在 (0, -60)。
    art->drawSolidRect(Vec2(-2.0f, -60.0f), Vec2(2.0f, 60.0f), Color4F::WHITE);
}

const char* ringFrameFor(float radius)
{
    if (radius < 45.0f) return BattleFrames::FX_RING_SMALL;
    if (radius < 85.0f) return BattleFrames::FX_RING_MEDIUM;
    return BattleFrames::FX_RING_LARGE;
}

float ringReferenceFor(float radius)
{
    if (radius < 45.0f) return RING_SMALL_RADIUS;
    if (radius < 85.0f) return RING_MEDIUM_RADIUS;
    return RING_LARGE_RADIUS;
}

std::vector<IconSheet::Entry> sheetEntries()
{
    std::vector<IconSheet::Entry> result;
    const Vec2 feet(0.0f, -MONSTER_REFERENCE);  // 脚底在身体中心正下方一个半径处

    // 同一套 4 倍稿绘制战场小图和手记立绘，切换皮肤时脚底和战斗半径不移动。
    const auto skin = [&](MonsterType type, bool guarded, bool cracked = false) {
        auto entry = makeEntry(cracked ? BattleFrames::BUCKLER_CRACKED : BattleFrames::monster(type, guarded),
                               MONSTER_HALF, MONSTER_REFERENCE, feet, 4.0f, [=](DrawNode* node) {
                                   drawMonster(node, type, MONSTER_REFERENCE, guarded, cracked);
                               });
        entry.page = IconSheet::PAGE_MONSTERS;
        result.push_back(std::move(entry));
    };
    for (int index = 0; index < static_cast<int>(MonsterType::Count); ++index)
    {
        const auto type = static_cast<MonsterType>(index);
        skin(type, false);
        if (MonsterGuard::kindOf(type) != MonsterGuard::Kind::None) skin(type, true);
    }
    skin(MonsterType::Buckler, true, true);

    result.push_back(makeEntry(BattleFrames::MARK_SLOW, MARK_HALF, MONSTER_REFERENCE, feet, 0.0f,
                               [](DrawNode* node) { drawSlowMark(node, MONSTER_REFERENCE); }));
    result.push_back(makeEntry(BattleFrames::MARK_STUN, MARK_HALF, MONSTER_REFERENCE, feet, 0.0f,
                               [](DrawNode* node) { drawStunMark(node, MONSTER_REFERENCE); }));
    result.push_back(makeEntry(BattleFrames::MARK_WINDUP, MARK_HALF, MONSTER_REFERENCE, feet, 0.0f,
                               [](DrawNode* node) { drawWindupMark(node, MONSTER_REFERENCE); }));

    for (const auto affix : {EliteAffix::Giant, EliteAffix::Swift, EliteAffix::Regen, EliteAffix::Command})
        result.push_back(makeEntry(BattleFrames::affixMark(affix), MARK_HALF, MONSTER_REFERENCE, feet, 0.0f,
                                   [affix](DrawNode* node) { drawAffixMark(node, affix, MONSTER_REFERENCE); }));

    result.push_back(makeEntry(BattleFrames::BOW, 46.0f, 1.0f, Vec2(0.0f, -22.0f), 0.0f, drawBow));
    result.push_back(makeEntry(BattleFrames::ARROW, 24.0f, 1.0f, Vec2::ZERO, 0.0f, drawArrow));
    result.push_back(makeEntry(BattleFrames::ENEMY_BOLT, 10.0f, 1.0f, Vec2::ZERO, 0.0f, drawEnemyBolt));
    result.push_back(makeEntry(BattleFrames::FIREBALL, 15.0f, 1.0f, Vec2::ZERO, 0.0f, drawFireball));

    // 特效部件。圆盘与小圆环 2 倍烘焙；大圆环、雷电、落痕画面大而线条粗，1 倍烘焙省图集面积。
    result.push_back(makeEntry(BattleFrames::FX_DISC, 36.0f, 32.0f, Vec2::ZERO, 2.0f,
                               [](DrawNode* node) { drawFxDisc(node, 32.0f); }));
    result.push_back(makeEntry(BattleFrames::FX_RING_SMALL, 39.0f, RING_SMALL_RADIUS, Vec2::ZERO, 2.0f,
                               [](DrawNode* node) { drawFxRing(node, RING_SMALL_RADIUS, 4.0f); }));
    result.push_back(makeEntry(BattleFrames::FX_RING_MEDIUM, 71.0f, RING_MEDIUM_RADIUS, Vec2::ZERO, 1.0f,
                               [](DrawNode* node) { drawFxRing(node, RING_MEDIUM_RADIUS, 4.0f); }));
    result.push_back(makeEntry(BattleFrames::FX_RING_LARGE, 117.0f, RING_LARGE_RADIUS, Vec2::ZERO, 1.0f,
                               [](DrawNode* node) { drawFxRing(node, RING_LARGE_RADIUS, 3.5f); }));
    result.push_back(makeEntry(BattleFrames::FX_LIGHTNING, 112.0f, 80.0f, Vec2(0.0f, -104.0f), 1.0f,
                               [](DrawNode* node) { drawFxLightning(node, 80.0f); }));
    result.push_back(makeEntry(BattleFrames::FX_STREAK, 64.0f, 1.0f, Vec2(0.0f, -60.0f), 1.0f, drawFxStreak));
    return result;
}
}  // namespace BattleArt

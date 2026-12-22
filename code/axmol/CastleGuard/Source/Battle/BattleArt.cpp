#include "Battle/BattleArt.h"

#include "Battle/BattleFrames.h"

#include <cmath>

using namespace ax;

namespace BattleArt
{
namespace
{
constexpr float MONSTER_HALF = 40.0f;  // 格子覆盖身体中心周围 ±40（翅膀最远，约 ±36；抗锯齿边缘再留余量）
constexpr float MARK_HALF = 36.0f;  // 蓄力环最大，外缘实测约 31，再留抗锯齿余量

Color4F monsterBodyColor(MonsterType type)
{
    switch (type)
    {
    case MonsterType::Fast:     return Color4F(0.90f, 0.50f, 0.15f, 1.0f);  // 橙
    case MonsterType::Ranged:   return Color4F(0.62f, 0.30f, 0.72f, 1.0f);  // 紫
    case MonsterType::Shield:   return Color4F(0.28f, 0.52f, 0.62f, 1.0f);  // 青钢
    case MonsterType::Bomber:   return Color4F(0.22f, 0.20f, 0.20f, 1.0f);  // 黑
    case MonsterType::Flyer:    return Color4F(0.88f, 0.88f, 0.82f, 1.0f);  // 浅白
    case MonsterType::Healer:   return Color4F(0.42f, 0.78f, 0.45f, 1.0f);  // 浅绿
    case MonsterType::Splitter: return Color4F(0.85f, 0.35f, 0.60f, 1.0f);  // 品红
    case MonsterType::Rager:    return Color4F(0.55f, 0.10f, 0.08f, 1.0f);  // 深红
    case MonsterType::Ghost:    return Color4F(0.80f, 0.88f, 0.95f, 1.0f);  // 幽白
    case MonsterType::Summoner: return Color4F(0.35f, 0.18f, 0.50f, 1.0f);  // 深紫
    case MonsterType::Aegis:    return Color4F(0.95f, 0.82f, 0.28f, 1.0f);  // 亮黄
    case MonsterType::Boss:     return Color4F(0.45f, 0.15f, 0.35f, 1.0f);  // 暗紫红
    default:                    return Color4F(0.72f, 0.22f, 0.18f, 1.0f);  // 红
    }
}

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

// 按类型画皮。读图识怪原则：每种怪都有专属的“零件”（盾环/引信/翅膀/十字…），
// 玩家不用记颜色，看零件就知道威胁类型和应对方式。
// 原稿以脚底为原点（身体中心在 (0, r)），这里整体下移 r，让身体中心落在图标中心，
// 烘焙格因此左右上下对称；显示时用 pivot 把脚底放回节点原点。
void drawMonster(DrawNode* art, MonsterType type, float r, bool shielded)
{
    const float k = r / 11.0f;  // 五官随体型等比缩放（11 是最初的占位体型）
    const auto P = [r](float x, float y) { return Vec2(x, y - r); };
    const Color4F body = monsterBodyColor(type);
    const Color4F horn(0.50f, 0.12f, 0.10f, 1.0f);
    art->drawSolidCircle(P(0, r), r, 0.0f, 20, body);  // 身体
    if (type != MonsterType::Ghost)  // 幽灵无角：轮廓圆润=非实体
    {
        art->drawSolidTriangle(P(-r * 0.7f, r * 1.7f), P(-r * 0.2f, r * 1.8f), P(-r * 0.5f, r * 2.3f), horn, horn);
        art->drawSolidTriangle(P(r * 0.7f, r * 1.7f), P(r * 0.2f, r * 1.8f), P(r * 0.5f, r * 2.3f), horn, horn);
    }
    art->drawSolidCircle(P(-5 * k, r + 3 * k), 2.5f * k, 0.0f, 8, Color4F::WHITE);  // 左眼
    art->drawSolidCircle(P(5 * k, r + 3 * k), 2.5f * k, 0.0f, 8, Color4F::WHITE);   // 右眼

    switch (type)
    {
    case MonsterType::Shield:
        // 盾环：头顶一道亮青色弧线护盾（免箭的视觉承诺）
        art->drawCircle(P(0, r), r + 4.0f, 0.0f, 24, false, Color4F(0.55f, 0.90f, 1.0f, 0.95f), 3.0f);
        break;
    case MonsterType::Bomber:
        // 引信：头顶一撮橙色火花 + 腹部橙心（“我会爆”的危险信号）
        art->drawSolidCircle(P(0, r), r * 0.45f, 0.0f, 12, Color4F(1.0f, 0.55f, 0.10f, 1.0f));
        art->drawLine(P(0, r * 1.8f), P(3 * k, r * 2.5f), Color4F(0.6f, 0.5f, 0.4f, 1.0f), 2.0f);
        art->drawSolidCircle(P(3 * k, r * 2.6f), 2.2f * k, 0.0f, 8, Color4F(1.0f, 0.75f, 0.15f, 1.0f));
        break;
    case MonsterType::Flyer:
    {
        // 翅膀：身体两侧各一片三角形羽翼（会飞的游击手，看一眼就知道走位不老实）
        const Color4F wing(0.70f, 0.78f, 0.85f, 1.0f);
        art->drawSolidTriangle(P(-r * 0.8f, r * 1.2f), P(-r * 2.0f, r * 1.9f), P(-r * 0.8f, r * 0.6f), wing, wing);
        art->drawSolidTriangle(P(r * 0.8f, r * 1.2f), P(r * 2.0f, r * 1.9f), P(r * 0.8f, r * 0.6f), wing, wing);
        break;
    }
    case MonsterType::Healer:
    {
        // 十字：头顶白色治疗十字（“我在给队友加血”）
        const float cy = r * 2.4f;
        art->drawSolidRect(P(-1.8f * k, cy - 6 * k), P(1.8f * k, cy + 6 * k), Color4F::WHITE);
        art->drawSolidRect(P(-6 * k, cy - 1.8f * k), P(6 * k, cy + 1.8f * k), Color4F::WHITE);
        break;
    }
    case MonsterType::Splitter:
        // 裂缝：身体中间一道白色竖缝（“我会一分为二”）
        art->drawLine(P(0, r * 0.3f), P(0, r * 1.8f), Color4F(1, 1, 1, 0.85f), 2.5f);
        break;
    case MonsterType::Rager:
    {
        // 怒眉：两道倒八斜线（“别把我打残”）
        const Color4F brow(0.15f, 0.05f, 0.05f, 1.0f);
        art->drawLine(P(-8 * k, r + 8 * k), P(-2 * k, r + 5 * k), brow, 2.5f);
        art->drawLine(P(8 * k, r + 8 * k), P(2 * k, r + 5 * k), brow, 2.5f);
        break;
    }
    case MonsterType::Summoner:
        // 法杖：身侧竖杖 + 顶端悬浮亮点（“我在造兵”）
        art->drawLine(P(r * 1.2f, 0), P(r * 1.2f, r * 2.6f), Color4F(0.45f, 0.30f, 0.20f, 1.0f), 3.0f);
        art->drawSolidCircle(P(r * 1.2f, r * 2.8f), 2.5f * k, 0.0f, 8, Color4F(0.85f, 0.55f, 1.0f, 1.0f));
        break;
    case MonsterType::Aegis:
        // 护符泡：金色厚环；破盾后换成不带环的那一帧
        if (shielded)
            art->drawCircle(P(0, r), r + 5.0f, 0.0f, 26, false, Color4F(1.0f, 0.85f, 0.25f, 0.95f), 4.0f);
        break;
    case MonsterType::Boss:
    {
        // 王冠：头顶三个尖三角（全场最大的怪 + 唯一的冠）
        const Color4F crown(1.0f, 0.80f, 0.20f, 1.0f);
        for (int i = -1; i <= 1; ++i)
        {
            const float cx = i * r * 0.55f;
            art->drawSolidTriangle(P(cx - r * 0.22f, r * 1.9f), P(cx + r * 0.22f, r * 1.9f), P(cx, r * 2.5f), crown,
                                   crown);
        }
        break;
    }
    default:
        break;
    }
}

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

    for (int index = 0; index < static_cast<int>(MonsterType::Count); ++index)
    {
        const auto type = static_cast<MonsterType>(index);
        result.push_back(makeEntry(BattleFrames::monster(type), MONSTER_HALF, MONSTER_REFERENCE, feet, 0.0f,
                                   [type](DrawNode* node) { drawMonster(node, type, MONSTER_REFERENCE, false); }));
    }
    result.push_back(makeEntry(BattleFrames::monster(MonsterType::Aegis, true), MONSTER_HALF, MONSTER_REFERENCE, feet,
                               0.0f, [](DrawNode* node) {
                                   drawMonster(node, MonsterType::Aegis, MONSTER_REFERENCE, true);
                               }));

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

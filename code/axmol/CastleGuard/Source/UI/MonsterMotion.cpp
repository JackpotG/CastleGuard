#include "UI/MonsterMotion.h"
#include "Battle/MonsterParts.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace
{
namespace key = monster_parts;

constexpr float rad = .01745329252f;
constexpr uint32_t gold = 0xffd067, red = 0xff5e34, blue = 0x71efff, mint = 0x80ff9f;
constexpr uint32_t pink = 0xff75d3, purple = 0xda83ff;

float ease(float start, float end, float t)
{
    const float u = std::clamp((t - start) / (end - start), 0.f, 1.f);
    return u * u * (3.f - 2.f * u);
}

// 单次出手的三个节拍。起手和挥下在命中时交接，短暂的停顿让玩家读得出触点。
// 受击、减速与暂停只影响外部时钟，不在显示节点另开计时器。
struct Stroke
{
    float prep, lift, hit, flash, recovery;
    explicit Stroke(const AttackCue& cue)
    {
        const float duration = MonsterAttack::windup(cue.action, cue.interval);
        prep = cue.until < 0 ? 0.f : std::clamp(1.f - cue.until / duration, 0.f, 1.f);
        const float settle = std::min(.34f, cue.interval * .4f);
        recovery = cue.since < 0 ? 1.f : std::min(cue.since / settle, 1.f);
        const float down = ease(.68f, 1, prep);
        lift = ease(0, .65f, prep) * (1 - down);
        hit = down + 1.f - ease(.1f, 1, recovery);
        flash = ease(.92f, 1.f, prep) + 1.f - ease(.08f, .67f, recovery);
    }
};

struct Artist
{
    MonsterPose& pose;
    const Stroke& beat;
    const float dx, dy;

    void part(const char* frame, float x, float y, float angle = 0.f,
              float sx = 1.f, float sy = 1.f, int depth = 1,
              uint32_t tint = 0xffffff, float opacity = 1.f)
    {
        if (opacity < .005f) return;
        assert(pose.count < pose.layers.size());
        if (pose.count >= pose.layers.size()) return;
        pose.layers[pose.count++] = {frame, x, y, angle, sx, sy, depth, tint, std::min(1.f, opacity)};
    }

    void glow(float x, float y, float size, uint32_t tint, float alpha, int depth = 4)
    {
        part(key::light, x, y, 0, size, size, depth, tint, alpha);
    }

    void impact(float x, float y, uint32_t tint, float size = 1.f)
    {
        const float p = beat.flash;
        glow(x, y, size, tint, p * .9f);
        part(key::spark, x, y, 14, size * 1.12f, size * .76f, 6, 0xfff6cd, p);
    }

    void claw(float side)
    {
        const auto [p, up, hit, flash, r] = beat;
        pose.angle = side * (-10 * up + 7 * hit);
        pose.y = -3 * up + 3 * hit;
        pose.sy = 1 + .055f * up - .12f * hit;
        part(key::talon, -side * 19, 7 + up * 3 - hit * 6, -side * (17 + hit * 28), -side * .76f, .76f);
        const float size = .76f + .24f * (up + hit);
        part(key::talon, side * (19 + 6 * up - 9 * hit), 7 - 18 * up + 11 * hit,
             side * (17 - 147 * up + 21 * hit), side * size, size, 2);
        part(key::ribbon, side * 6, 15, side * 17, -side * .83f, .86f, 3, gold, flash);
        impact(-side * 1, 33, gold, .65f);
    }

    void twinCut()
    {
        const auto [p, up, hit, flash, r] = beat;
        pose.y = up * -6 + hit * 7;
        pose.sy = 1 - .16f * hit;
        for (float side : {-1.f, 1.f})
        {
            const float swipe = side < 0 ? hit : ease(.58f, .95f, p) + 1 - ease(0, .79f, r);
            part(key::scythe, side * (18 + 6 * up - 7 * swipe), 5 - up * 10 + swipe * 6,
                 side * (18 - 86 * up + 40 * swipe), side * .88f, .88f);
            part(key::ribbon, -side * 6, 13, side * 33, side * .82f, .75f, 3, 0xffed85, flash);
        }
        part(key::streak, 0, -10, 0, 1.3f, 1.3f, -2, gold, hit * .8f);
        impact(0, 29, gold, .8f);
    }

    void chop(bool guarded, bool cracked)
    {
        const auto [p, up, hit, flash, r] = beat;
        pose.angle = 7 * up - 6 * hit;
        pose.y = -3 * up + 3 * hit;
        pose.sy = 1 - .11f * hit;
        // 左手从头侧绕到身前，右手收盾让开斧路。
        part(key::axe, -28 + up * 6 + hit * 10, 6 - up * 11 + hit * 2, 28 * up - 150 * hit, 1, 1, 2);
        if (guarded)
            part(cracked ? key::cracked : key::buckler, 12 + 6 * hit, 13 - 6 * up - hit * 4,
                 -12 * up + 13 * hit, 1, 1, 1);
        part(key::ribbon, -19, 17, 19, .93f, .96f, 3, 0xd7f5ff, flash);
        impact(-20, 37, gold);
    }

    void shear()
    {
        const auto [p, up, hit, flash, r] = beat;
        pose.sx = 1 + up * .13f - hit * .12f;
        pose.sy = 1 - up * .08f + hit * .08f;
        for (float side : {-1.f, 1.f})
        {
            part(key::pincer, side * (19 + 6 * up - 4 * hit), 6 - up * 4 + 10 * hit,
                 side * (19 - 61 * up + 30 * hit), side, 1, 2);
            part(key::ribbon, side * 8, 15, side * 8, -side * .76f, .8f, 3, pink, flash);
        }
        impact(0, 31, pink);
    }

    void smash()
    {
        const auto [p, up, hit, flash, r] = beat;
        pose.y = -7 * up + 5 * hit;
        pose.sx = 1 - .04f * up + .12f * hit;
        pose.sy = 1 + .08f * up - .2f * hit;
        for (float side : {-1.f, 1.f})
        {
            const float x = side * (20 + 5 * up - 5 * hit);
            const float y = 11 - 26 * up + 12 * hit;
            part(key::fist, x, y, -side * (77 * up - hit * 24), side * (1 + hit * .2f), 1 + hit * .2f, 2);
            glow(x, y, 1, red, up * .5f);
            part(key::streak, x, 9, side * 13, .71f, 1.2f, 1, gold, flash);
            impact(x, 34, red);
        }
    }

    void shoot()
    {
        const auto [p, up, hit, flash, r] = beat;
        const float aimed = ease(0, .42f, p) + 1 - ease(.16f, 1, r);
        const float draw = ease(.24f, .91f, p);
        pose.angle = -5 * draw + hit * 5;
        pose.y = -2 * draw - hit * 4;
        const float angle = std::atan2(dy, dx) * aimed;
        const float c = std::cos(angle), s = std::sin(angle);
        const float x = 40 - 29 * aimed, y = -2 + aimed * 23 - hit * 4;
        const float notch = -19 - draw * 10;
        const float nx = x + c * notch, ny = y + s * notch;
        part(key::bow, x, y, angle / rad, 1, 1, 2);
        const auto cord = [&](float ex, float ey) {
            const float tx = x + ex * c - ey * s, ty = y + ex * s + ey * c;
            part(key::thread, (tx + nx) * .5f, (ty + ny) * .5f, std::atan2(ty - ny, tx - nx) / rad,
                 std::hypot(ty - ny, tx - nx) / 32.f, 1, 1);
        };
        cord(-10, -26);
        cord(-11, 23);
        if (r > .47f) part(key::shaft, nx, ny, angle / rad, 1, 1, 3, 0xffffff, ease(.47f, .78f, r));
        glow(x, y, .7f, purple, draw * .69f);
        impact(x, y, purple, .84f);
    }

    void seal(bool guarded)
    {
        const auto [p, up, hit, flash, r] = beat;
        const uint32_t hue = guarded ? blue : 0x9f9fd1;
        pose.y = -5 * up + hit * 3;
        for (float side : {-1.f, 1.f})
        {
            const float x = side * (28 + up * 2 - hit * 17);
            const float y = -6 - up * 11 + hit * 21;
            part(guarded ? key::palm : key::unsealed, x, y, side * (up * 51 + hit * 147), side, 1, 2);
            glow(x, y, .85f, hue, (up + hit) * (guarded ? .86f : .3f));
            part(key::ray, x, 23, side * 17, .97f, .65f, 3, hue, flash);
        }
        impact(0, 33, hue, guarded ? 1.2f : .7f);
    }

    void fuse(float phase)
    {
        // 手记在引信燃尽后只播爆光。战场上的自爆由接触事件回收怪物并产生爆炸。
        if (beat.recovery < 1.f)
        {
            const float t = beat.recovery, flare = 1.f - t;
            pose.sx = pose.sy = .62f + .38f * ease(.18f, 1, t);
            glow(0, -2, 2.f + .7f * t, red, flare);
            glow(0, -2, 1.56f * flare, gold, flare);
            for (int i = 0; i < 6; ++i)
            {
                const float angle = 60.f * i + 16.f;
                const float d = 14 + 32 * t;
                part(key::ray, d * std::sin(angle * rad), -d * std::cos(angle * rad),
                     angle, .85f * flare, .69f * flare, 5, 0xffbd3f, flare);
            }
            impact(0, 3, gold, 1.75f);
            return;
        }
        const float burn = ease(0, 1, beat.prep);
        const float len = 1 - .88f * burn;
        const float flicker = .09f * std::sin(phase * 9);
        const float size = 1 + burn * .37f + flicker;
        pose.sx = pose.sy = 1 + burn * (.14f + flicker);
        part(key::wick, 0, -30, 0, len, len);
        part(key::flame, 14 * len, -30 - 15 * len, 9 * flicker, size, size, 2);
        glow(14 * len, -30 - 15 * len, .77f + burn, gold, .46f + burn * .41f);
        glow(0, 3, 1.83f, red, burn * .88f);
        part(key::spark, 0, 2, 9, 1 + burn, 1 + burn, 5, 0xfff0a7, ease(.81f, 1, burn));
    }

    void wingBolt(float phase)
    {
        const auto [p, up, hit, flash, r] = beat;
        const float radius = 2.04f - .45f * p;
        part(key::sigil, 0, 0, -82 * p, radius, radius, -2, 0xff7421, ease(0, .25f, p));
        const float beatAngle = 19 * std::sin(phase * 3) * (1 - up - hit);
        pose.y = -5 * up - 4 * hit;
        for (float side : {-1.f, 1.f})
            part(key::wing, side * 19, 0, side * (beatAngle - 42 * up + 55 * hit), side, 1, -1);
        const float aim = std::atan2(dy, dx);
        const float x = 18 * std::cos(aim), y = 18 * std::sin(aim);
        glow(x, y, 1.2f, red, up + hit);
        const float scale = ease(0, .89f, p) * .78f;
        part(key::orb, x, y, aim / rad - 90, scale, scale, 5, 0xffffff, scale * 2);
        part(key::streak, x * 1.6f, y * 1.6f, aim / rad - 90, .7f, .75f, 4, gold, flash);
        impact(x, y, gold, .86f);
    }

    void heal()
    {
        const auto [p, up, hit, flash, r] = beat;
        const float call = up + hit;
        pose.y = -3 * up + 3 * hit;
        for (float side : {-1.f, 1.f})
        {
            part(key::leaf, side * 21, 13 - up * 6, side * (39 - 52 * up + 26 * hit), side, 1, 2);
            part(key::spark, side * (29 + 10 * r), 8 - 43 * r, side * 13, .48f, .64f, 3, mint, hit);
        }
        const float y = -30 - call * 11;
        glow(0, y, 1.4f, mint, call, 1);
        part(key::cross, 0, y, 0, 1 + .17f * call, 1 + .17f * call, 2);
        part(key::sigil, 0, 20, 0, 1.1f + .94f * r, .46f + .4f * r, -1, mint, hit);
        impact(0, y, mint);
    }

    void haunt(float leading)
    {
        const auto [p, up, hit, flash, r] = beat;
        pose.y = -10 * up + hit * 6;
        pose.angle = leading * (up * 10 - 6 * hit);
        for (float side : {-1.f, 1.f})
        {
            const float reach = side == leading ? hit : ease(.51f, .92f, p) + 1 - ease(.03f, .9f, r);
            const float x = side * (20 - reach * 8);
            const float y = 1 - 6 * up + reach * 14;
            part(key::wisp, x, y, side * (-32 * up + 20 * reach), side * .81f, .76f + reach * .32f, 2,
                 0xffffff, .43f + .55f * (up + hit));
            part(key::ray, x, y + 12, side * 11, .85f, .95f, 1, blue, hit);
            glow(x, y + 7, .7f, blue, up + hit);
        }
        impact(0, 32, blue, .87f);
    }

    void summon()
    {
        const auto [p, up, hit, flash, r] = beat;
        pose.y = -4 * up + hit * 3;
        pose.angle = -5 * up + hit * 5;
        // 法杖绕握点转动。宝石的位置由同一变换计算，落杖时亮起的阵纹留在地面。
        const float x = 32 - up * 6, y = 7 - up * 12 + hit * 5;
        const float a = (26 * up - hit * 12) * rad;
        part(key::staff, x, y, a / rad, 1, 1, 2);
        const float tx = x + 6 * std::cos(a) + 40 * std::sin(a);
        const float ty = y + 6 * std::sin(a) - 40 * std::cos(a);
        glow(tx, ty, 1.23f, purple, .96f * up);
        part(key::spark, tx, ty, p * 85, .71f, .71f, 5, 0xffefff, up);
        part(key::sigil, 27, 25, 0, .93f + hit * .4f, .4f + .16f * hit, -1, purple, up * .56f + hit);
        part(key::streak, 27, 9, 0, .9f, 1, 3, purple, flash);
        impact(26, 27, purple, 1.25f);
    }

    void brand(bool guarded)
    {
        const auto [p, up, hit, flash, r] = beat;
        pose.angle = -9 * up + hit * 5;
        pose.y = -8 * up + hit * 9;
        pose.sy = 1 + .05f * up - .18f * hit;
        // 金环在身后旋转蓄势，护符沿胸前压向墙头。破防后只有实体护符参与撞击。
        if (guarded)
            part(key::ward, 0, -4 * up + 8 * hit, 57 * up + 180 * hit + 180 * ease(.1f, 1.f, r),
                 1.f + .12f * up, 1.f - .28f * hit, -1);
        const uint32_t tint = guarded ? gold : 0xffb673;
        const float scale = 1.f + .44f * up + (guarded ? 1.03f : .68f) * hit;
        const float y = 16 - 5 * up + 10 * hit;
        glow(0, y, .83f * scale, tint, up * (guarded ? .93f : .35f), 1);
        part(key::pendant, 0, y, up * 45, scale, scale, 2);
        for (float side : {-1.f, 1.f})
            part(key::streak, side * 20, 9, -side * 12, .65f, .96f, -1, tint, hit * .86f);
        impact(0, 32, tint, guarded ? 1.45f : .85f);
    }

    void crownVolley()
    {
        const auto [p, up, hit, flash, r] = beat;
        const float raise = ease(.02f, .53f, p);
        const float join = ease(.61f, .98f, p);
        const float open = 1.f - ease(.23f, 1, r);
        const float brace = raise * (1 - join);
        pose.y = -4 * brace - open * 5;
        pose.sy = 1.f + .06f * brace - .09f * open;
        // 细符文从身后向内收束，手臂、王冠和三枚火种始终位于预警之前。
        const float radius = 2.62f - .43f * p;
        part(key::sigil, 0, -8, 58 * p, radius, radius, -2, 0xfa791e, ease(0, .14f, p));
        // 两肩抬起，双拳与王冠各蓄一焰。双拳收向胸口后，在三弹离手时向外张开。
        for (float side : {-1.f, 1.f})
        {
            const float catchUp = ease(0.f, .22f, r);
            const float gather = join + 1 - catchUp;
            const float spread = open * catchUp;
            const float x = side * (31 + 6 * brace - 15 * gather + 12 * spread);
            const float y = 11 - 24 * brace + 5 * gather - 5 * spread;
            part(key::pauldron, side * 20, 7, side * (-53 * brace + 20 * gather - spread * 18), side, 1);
            part(key::gauntlet, x, y, side * (-59 * brace + 27 * gather - spread * 36),
                 side * .86f, .86f, 2);
            glow(x, y, 1.15f, red, brace + .62f * gather, 3);
        }
        glow(0, -23, 1.5f, red, raise + open * .38f);
        for (int i = 0; i < MonsterAttack::fanCount; ++i)
        {
            const float side = i - 1.f;
            const float charge = ease(i == 1 ? .04f : .24f, .75f, p);
            const float x = side * (39 - 29 * join);
            const float y = (i == 1 ? -25.f : -16.f) * (1 - join) + 8 * join;
            const float size = (.18f + .68f * charge) * (1 - .24f * join);
            part(key::orb, x, y, -side * (28 - 19 * join), size, size, 5, 0xffffff, charge);
            // 三道余焰直接沿三枚实际弹丸的目标方向延伸。
            const float a = std::atan2(dy, dx + MonsterAttack::fanOffset(i));
            const float d = 22 + 19 * r;
            part(key::streak, d * std::cos(a), d * std::sin(a), a / rad - 90,
                 .49f, 1.04f, 4, i == 1 ? 0xffef91 : 0xff8535, flash);
        }
        impact(0, 10, gold, 1.56f);
    }
};
}  // namespace

MonsterPose MonsterPose::sample(const AttackCue& cue, bool guarded, bool cracked,
                                float targetX, float targetY, float phase)
{
    MonsterPose out;
    const Stroke beat(cue);
    // 没有弹道的样本默认正对城墙。手记与战斗共用关节、招式与出手时机。
    Artist a{out, beat, targetX, targetY > 0 ? targetY : 1.f};
    const unsigned strike = beat.recovery < 1 && cue.strikes > 0 ? cue.strikes - 1 : cue.strikes;
    const float side = strike % 2 == 0 ? 1.f : -1.f;
    switch (cue.action)
    {
    case MonsterAction::Claw: a.claw(side); break;
    case MonsterAction::TwinCut: a.twinCut(); break;
    case MonsterAction::Shoot: out.torso = key::archer; a.shoot(); break;
    case MonsterAction::Axe: out.torso = key::guard; a.chop(guarded, cracked); break;
    case MonsterAction::Seal:
        out.torso = guarded ? key::weaver : key::brokenWeaver;
        a.seal(guarded);
        break;
    case MonsterAction::Detonate: out.torso = key::powder; a.fuse(phase); break;
    case MonsterAction::WingBolt: out.torso = key::bat; a.wingBolt(phase); break;
    case MonsterAction::Heal: out.torso = key::medic; a.heal(); break;
    case MonsterAction::Shear: a.shear(); break;
    case MonsterAction::Smash: out.torso = key::giant; a.smash(); break;
    case MonsterAction::Haunt: a.haunt(side); break;
    case MonsterAction::Summon: out.torso = key::mage; a.summon(); break;
    case MonsterAction::Brand: out.torso = key::bearer; a.brand(guarded); break;
    case MonsterAction::CrownVolley: out.torso = key::lord; a.crownVolley(); break;
    case MonsterAction::None: break;
    }
    return out;
}

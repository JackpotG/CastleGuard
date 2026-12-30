#include "UI/BowMotion.h"
#include "Scene/KingdomLayout.h"

namespace bow_motion
{
bool Handoff::request(bool mounted, bool emergency)
{
    if (_mounted == mounted) return false;
    _mounted = mounted;
    _emergency = !mounted && emergency;
    _duration = mounted ? 1.35f : _emergency ? 1.53f : 1.18f;
    _elapsed = 0;
    return true;
}

void Handoff::advance(float dt)
{
    if (_duration <= 0) return;
    _elapsed += dt;
    // 中途反向时从当前展开程度折返，不能跳回端点。
    _position = saturate(_position + (_mounted ? -dt : dt) / _duration);
}

float Bolt::offset(float distance) const
{
    // 视觉箭尖的额外长度在墙内收回。斜射、多箭仍沿每支箭各自的射线前进。
    constexpr float insideWall = kingdom_layout::pivotDepth - BowPose::releaseReach;
    return (head() - BowPose::releaseReach) * (1.f - saturate(distance / insideWall));
}

float Bolt::criticalScale(float age, float distance) const
{
    // 暴击箭放大时，尾羽不能倒退拉回弓弦。逆风下按箭尖实际前进量放慢放大。
    constexpr float growth = .22f, begin = .02f, end = .09f;
    // ease 的最大斜率是 1.5，按此速度推进才能抵消箭身最长一帧的增长。
    constexpr float speed = 1.5f * length * growth / (end - begin);
    const float travel = nock - tailAt(distance);
    return 1 + growth * ease(begin, end, std::min(age, travel / speed));
}

Pose Pose::sample(float time, float handoff, const BowPose& reload, std::optional<float> departingNock)
{
    Pose v{};
    v.p = saturate(handoff);
    v.time = time;
    v.age = reload.progress * .79f;
    v.draw = reload.draw - .49f * reload.rebound;
    v.load = reload.arrow;
    const float t = v.age;
    v.lift = ease(.14f, .77f, v.p);
    v.open = ease(.395f, .795f, v.p) + .065f * flare(v.p, .65f, .94f);
    v.flash = flare(v.p, .14f, .92f);
    const float phase = (time - 1.62f) * pi;
    v.rise = std::cos(phase);
    v.follow = std::cos(phase - .84f);
    const float settle = flare(v.open, .12f, .97f);
    v.strike = impulse(t, 0, .038f, .148f);
    v.kick = impulse(t, 0, .048f, .161f) - .34f * impulse(t, .105f, .188f, .328f);
    v.wings = v.open * (3.3f * std::cos(phase - 1.25f) + .55f * settle);
    const float size = 1 + .11f * v.lift;
    v.sx = .9536f * size;
    v.sy = .688f * size;
    v.rigid = ease(0, 1, v.open);
    v.loadBow(settle, departingNock);
    v.flexLimbs(settle);
    v.releaseString(reload.progress, departingNock);
    return v;
}

void Pose::loadBow(float settle, std::optional<float> departingNock)
{
    // 机架约束弓心，仍由外臂弯曲。悬弓先前顶，随后整把弓随弦后坐，接近满弦时减速。
    constexpr float gripTravel = 11.f, drawTravel = 18.75f;
    const float mounted = lift * (9 + 2.32f * rise) + settle * 1.2f - 2.1f * open * kick;
    const float force = draw < 0 ? .48f * draw : draw + .58f * draw * (1 - draw);
    const float brace = 2.2f * impulse(age, .15f, .262f, .39f) - 1.25f * impulse(age, .47f, .61f, .752f);
    const float recoil = 1.55f * impulse(age, .018f, .062f, .12f) - 1.7f * impulse(age, .082f, .142f, .216f);
    height = blend(mounted, 15 + 1.15f * rise - gripTravel * force + brace + recoil);

    // 整箭沿射路移动，满弦时弓心与箭尾的悬浮量相同，静止待发时弦角不会漂移。
    const float vibration = impulse(age, .074f, .131f, .187f) - .46f * impulse(age, .142f, .19f, .25f);
    const float hover = (1 - rise) * ease(0, 1, draw);
    const float pull = 13 * draw + 2 * lift * hover + 3.2f * vibration * (1 - ease(.135f, .18f, age));
    bolt.width = 1 + .07f * lift;
    bolt.nock = Bolt::restNock + blend(pull, drawTravel * force + 1.15f * hover);
    if (departingNock && age < .14f)
    {
        // 快箭越过空弦的回弹极限就脱离。慢箭多推一程，平滑交回装填时钟。
        const float contact = std::max(*departingNock, Bolt::restNock - 6.5f);
        const float free = contact > bolt.nock ? ease(.078f, .14f, age) : ease(.019f, .054f, age);
        const float correction = (contact - bolt.nock) * (1 - free);
        bolt.nock += correction;
        // 同步修正握把，避免高速连射时弓心已向前弹开、两端仍被箭尾拽住。
        height -= rigid * (gripTravel / drawTravel) * correction;
    }
    tail = (bolt.nock + height) / sy;
}

void Pose::flexLimbs(float settle)
{
    // 悬弓的金臂、榫口和晶石保持固定间距。交接到机架时逐渐恢复原有的弯臂动作。
    bend = std::max(draw, .44f * draw) + .075f * impulse(age, .104f, .143f, .201f);
    // 中段平展，蓝晶以外保留反曲。机架满弦时回到原画转角，空弦时只略微抬起内臂。
    shoulder = blend(-.01f + .0564f * bend, .05f);
    const float c = std::cos(shoulder), s = std::sin(shoulder);
    hingeX = 37 * c;
    hingeY = 37 * s;
    clampX = 25 * c - 2 * s;
    clampY = 25 * s + 2 * c;
    const float recoil = impulse(age, 0, .058f, .158f) - .32f * impulse(age, .099f, .173f, .27f);
    gap = blend(open * (14.85f + 1.06f * follow - .8f * (1 - bend) + .7f * settle + 1.8f * recoil), 15);
    drift = gap * s / c + (1 - rigid) * open * (2.25f * rise - 2.8f * follow - 1.2f * recoil);
    solveLimbTips();
}

void Pose::solveLimbTips()
{
    const float c = std::cos(tilt), s = std::sin(tilt);
    const float x = 39 * c - tip * s;
    const float y = hingeY + drift + 39 * s + tip * c;
    // 两种形态共用反曲外臂。搭箭后靠两端向内收表现受力，空弦时弓梢仍然上挑。
    halfChord = sx * (76 + 14 * saturate(open));
    const float pull = (tail - y) * sy;
    const float reach = std::sqrt(std::max(0.f, halfChord * halfChord - pull * pull)) / sx;
    // 悬弓沿用 91.73 的整臂长，榫口处金臂的切线与内臂对齐。
    lever = blend((reach - hingeX - gap) / x, .850291f);
    if (rigid == 0)
    {
        swing = 0;
        tipX = reach;
        tipY = y;
        return;
    }

    // 弓心、弓梢、弦心组成三角形。固定整臂和半弦的长度，解出绕弓心的转角。
    // 必须先换算到等比例坐标，直接在横纵密度不同的原稿上旋转会拉伸金臂。
    const float armX = (hingeX + gap + x * lever) * sx, armY = y * sy;
    const float arm2 = armX * armX + armY * armY;
    const float span = tail * sy;
    const float depth = (arm2 + span * span - halfChord * halfChord) / (2 * span);
    const float width = std::sqrt(std::max(0.f, arm2 - depth * depth));
    swing = std::atan2(depth, width) - std::atan2(armY, armX);
    tipX = width / sx;
    tipY = depth / sy;
}

void Pose::releaseString(float progress, std::optional<float> departingNock)
{
    // 弓臂仍按原有受力三角形转动。只有搭箭时，弦心才必须停在搭箭点。
    const float depth = tail - tipY;
    if (progress >= BowPose::nockStart)
    {
        // 搭箭时先将弦收回箭槽，整箭在接触后显形。箭羽与箭头共用原先的刚性位移。
        const float reach = depth * ease(BowPose::nockStart, BowPose::pullStart, progress);
        load *= ease(BowPose::pullStart, .30f, progress);
        const float taut = ease(.06f, .47f, load);
        string = {tipY, reach * taut, reach * (1 - taut)};
        return;
    }

    // 箭尾还在两钉之间时，弦心跟着真实的箭尾。逆风、暴击和连射也要在下一箭到来前松弦。
    // 贴墙命中、回收后已没有箭尾施力，不能把弦重新拉回虚拟搭箭点。
    const float travel = departingNock ? std::max(0.f, (*departingNock + height) / sy - tipY) : 0.f;
    const float release = travel * (1 - ease(.09f, .15f, progress));
    const float pull = release * ease(0, .8f * depth, release);
    const float ring = -2.6f * impulse(progress, .083f, .104f, .127f)
                     + .85f * impulse(progress, .127f, .141f, .158f);
    string = {tipY, pull, release - pull + ring * (1 - ease(0, 5, release * sy)) / sy};
}

Pinion Pose::pinion(int rank, float beat) const
{
    // 机弓三层飞羽依次展开。悬弓把羽根和整段金臂锁在同一个转轴上。
    const float lag = float(2 - rank);
    const float spread = ease(.01f + rank * .08f, .78f + rank * .11f, lift);
    const float loadBend = bend - .15f * lag * saturate(bend) * (1 - saturate(bend));
    const float followBend = 1 + (loadBend - 1) * ease(0, .053f + .014f * lag, age);
    const float flex = followBend - .52f;
    const float base = .85f + .11f * spread;
    const float breath = .019f * std::sin(time * tau / 3);
    const float x = blend((16 + 2 * open) * base, 17.3f);
    // 羽根固定在悬弓内臂上方，保留完整翼展与上扬角度。
    const float root = 17.3f * (hingeY / hingeX) * (sy / sx) - 10;
    const float y = blend(-11 * lift - 8 * open - wings + 1.9f * flex + height, root);
    const float c = std::cos(swing), s = std::sin(swing);
    const float angle = .008f * spread - .014f * open * follow + (.114f + .038f * rank) * flex;
    return {x * c - y * s, x * s + y * c - height,
            blend(base * (1 - .135f * flex), .937f),
            blend((.74f + .21f * spread + breath + .08f * beat) * (1 - .11f * flex), .904f),
            swing + blend(angle, -.027f)};
}
}  // namespace bow_motion

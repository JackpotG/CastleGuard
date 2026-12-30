#include "UI/JudgmentMotion.h"

#include <algorithm>
#include <cmath>

using namespace ax;
namespace
{
using Id = ResearchSpellId;
constexpr auto ground = SpellMotion::Plane::Ground;
constexpr auto flight = SpellMotion::Plane::Flight;
constexpr float tau = 6.2831853f;

float unit(float x) { return std::clamp(x, 0.f, 1.f); }
float ease(float t) { const float v = 1 - unit(t); return 1 - v*v*v; }
Vec2 radial(float angle) { return {std::sin(angle), std::cos(angle)}; }

// 对每个分区独立取样，不消耗战斗随机数。值只和本局、法术、施放编号及段号有关。
uint32_t mix(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    return x ^ (x >> 16);
}
}

JudgmentMotion::JudgmentMotion(const SpellBurst& burst, const Rect& field, uint32_t skySeed)
    : _burst(burst), _field(field), _seed(mix(skySeed + 37U * static_cast<uint32_t>(burst.id))),
      _light(burst.id == Id::Armageddon ? 0xff9b32 : burst.id == Id::IceAge ? 0x76faff : 0xcf9bff)
{
}

float JudgmentMotion::sample(int i, int channel) const
{
    const auto number = mix(_burst.castId) + 7919U * _burst.pulse;
    return (mix(_seed + 101U * i + 65537U * channel + number) >> 8) / 16777216.f;
}

Vec2 JudgmentMotion::site(int i) const
{
    // 近墙、中场、远端各分三路。相邻两段换半区，保证同一路的落点也会挪动。
    const int col = i % 3;
    const int row = i / 3;
    const auto half = (mix(_seed + i) + _burst.castId + _burst.pulse) & 1U;
    const float x = .189f + .311f * col + (half ? 1 : -1) * (.045f + .068f * sample(i,0));
    const float y = .176f + .309f * row + .217f * (sample(i,1) - .5f);
    return {_field.getMinX() + _field.size.width * x, _field.getMinY() + _field.size.height * y};
}

float JudgmentMotion::strength(int i) const
{
    const float scale = _field.size.width / 720;
    return scale * (i == 4 ? 1.32f : .72f + .33f * sample(i,2));
}

float JudgmentMotion::slant(int i) const
{
    return (i%3 == 0 ? 1 : i%3 == 2 ? -1 : sample(i,3) < .5f ? -1 : 1)
           * (.16f + .36f * sample(i,4));
}

void JudgmentMotion::aim(Pose& out, float age) const
{
    const float w = _field.size.width, h = _field.size.height;
    out.add("spell-veil", {_field.getMidX(),_field.getMidY()}, w/144, h/210, 0, .28f, 0x141636);
    for (int i = 0; i < sites; ++i)
    {
        const float r = strength(i);
        out.add("spell-aura", site(i), 2.35f*r, 2*r, 0, .65f, _light);
        out.add("spell-edict", site(i), .66f*r, .48f*r, 0, .9f);
        out.add("spell-glint", site(i), .64f*r, r, .8f*age, 1);
    }
}

// 跨段连续的翼冠。首段之前 timeFromHit 为负，最后一击的余光才收翼。
void JudgmentMotion::sky(Pose& out, float timeFromHit) const
{
    const auto& s = _burst.stats;
    const bool frost = _burst.id == Id::IceAge;
    const float elapsed = std::max(0.f, s.castDelay + _burst.pulse*s.pulseInterval + timeFromHit);
    const float left = (s.pulses - 1 - _burst.pulse)*s.pulseInterval - timeFromHit +
                       (frost ? iceLife : SpellMotion::lifetime);
    const float rise = ease(elapsed/.29f);
    const float power = (.33f + .67f*rise) * ease(left/(frost ? .62f : .48f));
    const float w = _field.size.width, h = _field.size.height;
    const float scale = w / 720;
    const uint32_t dark = _burst.id == Id::Armageddon ? 0x380d27 : frost ? 0x052849 : 0x1b0b43;
    out.add("spell-veil", {_field.getMidX(),_field.getMidY()}, w/144, h/210, 0, .81f*power, dark);
    const Vec2 crest(_field.getMidX(), _field.getMaxY() - h*(.105f + .052f*rise));
    const float breath = .5f + .5f * std::cos(5*elapsed);
    out.add("spell-aura", crest, 5.7f*scale, 2.7f*scale, 0, .95f*power, _light);
    out.add("spell-dial", crest, 1.31f*scale, 1.31f*scale, elapsed*.55f, .77f*power, 0xffedb4);
    for (float side : {-1.f,1.f})
    {
        const float spread = (.35f+.88f*rise)*scale;
        out.add("spell-pinion", crest, side*spread, scale*(1.24f+.13f*breath),
                side*(.69f*(1-rise) + .13f*breath), power);
    }
    out.add("spell-diadem", crest, scale, scale, 0, power);
    out.add("spell-glint", crest, 1.28f*scale, (1.4f+breath)*scale, 0, power, _light);
}

void JudgmentMotion::prepare(Pose& out, float remaining, float window) const
{
    const float charge = ease(1-remaining/std::min(window,.43f));
    if (charge <= 0) return;
    for (int i = 0; i < sites; ++i)
    {
        const auto p = site(i);
        const float r = strength(i);
        out.add("spell-aura", p, r*2.1f, r*1.5f, 0, .72f*charge, _light, ground);
        out.add("spell-edict", p, r*.76f, r*.5f, 0, charge*.87f, 0xffffff, ground);
        if (_burst.id == Id::Armageddon) meteor(out,i,remaining,false);
    }
}

void JudgmentMotion::meteor(Pose& out, int i, float remaining, bool muted) const
{
    const float window = _burst.pulse ? _burst.stats.pulseInterval : _burst.stats.castDelay;
    const float travel = std::min(window,.26f + .16f*sample(i,5));
    if (remaining >= travel) return;
    const float t = unit(1-remaining/travel);
    const float a = slant(i), r = strength(i)*(muted ? .55f : 1.f);
    const float distance = _field.size.height*(.41f + .26f*sample(i,6));
    const Vec2 rock = site(i) + radial(a)*(distance*(1-.32f*t-.68f*t*t));
    const float opacity = ease(t*3)*(muted ? .72f : 1.f);
    if (!muted) out.add("spell-ray", rock, r*.92f, r*(.48f+.46f*t), a, t, 0xffab37, flight);
    out.add("spell-comet", rock, r*1.04f, r*(.89f+1.18f*t), a, opacity, 0xffffff, flight);
    out.add("spell-meteor", rock, r*1.22f, r*1.22f, 4*t+a, opacity, 0xffffff, flight);
}

// 被后一次施法接替后保留所有弹道和地面触点，撤下占据天空的长枝与碎屑。
void JudgmentMotion::afterglow(Pose& out, float timeFromHit) const
{
    for (int i=0; i<sites; ++i)
    {
        if (timeFromHit < 0)
        {
            if (_burst.id == Id::Armageddon) meteor(out,i,-timeFromHit,true);
            continue;
        }
        const float t = unit(timeFromHit / (_burst.id == Id::IceAge ? iceLife : SpellMotion::lifetime));
        const float r = strength(i)*(.43f+.28f*ease(3*t)), power = .8f*(1-t*t);
        const auto p = site(i);
        if (_burst.id == Id::Armageddon)
        {
            out.add("spell-fissure", p, r*1.4f, r, slant(i), power, 0xffffff, ground);
            out.add("spell-pyre", p, r, r*(1-t), slant(i)*.4f, power, 0xffffff, ground);
        }
        else if (_burst.id == Id::IceAge)
            out.add("spell-flake", p, r, r, slant(i), power, 0xffffff, ground);
        else
            out.add("spell-arc", p, r, r, slant(i)+t, power, 0xffffff, ground);
        out.add("spell-glint", p, r, r, .1f, 1-unit(timeFromHit/.19f), _light);
    }
}

void JudgmentMotion::eruption(Pose& out, int i, float age) const
{
    const float t = unit(age/SpellMotion::lifetime);
    const float r = strength(i), a = slant(i);
    const Vec2 p = site(i);
    const float expansion = ease(t*2.2f);
    const float heat = 1-t*t;
    const float spread = r*(.58f+.58f*expansion);
    out.add("spell-fissure", p, spread, .79f*spread, a, heat, 0xffffff, ground);
    out.add("spell-edict", p, spread, .69f*spread, 0, (1-t)*.93f, 0xffffff, ground);
    out.add("spell-pyre", p, r*heat, r*(.32f+.89f*ease(6*t))*heat, a*.27f, heat);
    for (int j = 0; j < 4; ++j)
    {
        const float angle = tau*j/4 + a + .76f;
        const auto direction = radial(angle);
        out.add("spell-flame", p + direction*(expansion*31*r), r*.67f,
                r*(.31f+.6f*expansion)*heat, angle-.62f*t, heat);
        const auto shard = p + (direction*(116*ease(t)) + Vec2(0,197*t-252*t*t))*r;
        out.add("spell-cinder", shard, r*(1-t), r*(1-t), angle+7*t, heat);
    }
}

void JudgmentMotion::glacier(Pose& out, int i, float age) const
{
    const float t = age/iceLife;
    const auto p = site(i);
    const float a = slant(i), r = strength(i);
    const float grow = ease((age-.125f*sample(i,5))/.23f);
    const float frost = 1-ease((t-.52f)/.48f);
    const float cover = r*(.58f+1.19f*ease(t*3));
    out.add("spell-frost", p, cover, cover, a, 1-t*t, 0xffffff, ground);
    out.add("spell-flake", p, r*1.22f, r*1.22f, a+.48f*grow, frost, 0xffffff, ground);
    out.add("spell-edict", p, r, r*.75f, 0, frost*.82f, 0xffffff, ground);
    for (int j = -2; j <= 2; ++j)
    {
        const float angle = a*.6f + j*.59f;
        const float height = r*(1.8f-.54f*std::abs(j))*(.09f+.91f*grow);
        out.add("spell-ice", p + Vec2(11*j*r,0), r*(.34f+.48f*grow)*frost,
                height*frost, angle, frost);
        const auto shard = p + (radial(angle)*(161*ease(t*1.4f))+Vec2(0,105*t-241*t*t))*r;
        out.add("spell-shard", shard, r*.58f, r*.73f, angle+4*t, grow*frost);
    }
}

void JudgmentMotion::tempest(Pose& out, int i, float age) const
{
    constexpr const char* bolts[] = {"spell-bolt0","spell-bolt1","spell-bolt2"};
    const Vec2 p = site(i);
    const float r = strength(i), a = slant(i);
    const float t = unit(age/SpellMotion::lifetime);
    const float light = 1-unit(age/(.23f+.17f*sample(i,5)));
    const float size = r*(.31f+.74f*ease(3*t));
    out.add("spell-edict", p, size, .69f*size, 0, 1-t, 0xffffff, ground);
    out.add("spell-arc", p, size, size, a+1.34f*t, 1-t*t);
    // 每条旁支只接向相邻一处，先亮的主干和弯折的余电不会围成网格。
    const int other = i%3 == 1 ? i+3 : i+(i%3==0 ? 1 : -1);
    if (other < sites)
    {
        const Vec2 d = site(other)-p;
        const float arc = ease(age/.11f)*(1-t);
        out.add("spell-link", p, d.length()/236, r*(.68f+arc), -std::atan2(d.y,d.x), arc);
    }
    // 近墙三道主雷贯穿中路和两翼，其余电枝只跨一段距离，避免九道长雷挤在翼冠上。
    const float reach = i<3 ? .91f : i<6 ? .36f : .20f;
    const float h = std::min(_field.getMaxY()-p.y+50, _field.size.height*reach);
    const float bend = i<3 ? .37f*a : a;
    const float length = h/std::cos(bend);
    out.add("spell-ray", p, r*light, length/400, bend, light*.9f, _light);
    out.add(bolts[static_cast<int>(sample(i,6)*3)], p, r*(.46f+.57f*light),
            length/438, bend, light*1.68f);
    for (int j=0; j<3; ++j)
    {
        const float angle = a + tau*j/3;
        out.add("spell-surge", p + radial(angle)*(r*43*ease(t*2)), .44f*r,
                (.8f-.15f*j)*r*(1-t), angle, 1-t);
    }
}

void JudgmentMotion::impact(Pose& out, float age) const
{
    for (int i=0; i<sites; ++i)
    {
        switch (_burst.id)
        {
        case Id::Armageddon: eruption(out,i,age); break;
        case Id::IceAge: glacier(out,i,age); break;
        case Id::Ragnarok: tempest(out,i,age); break;
        default: return;
        }
        const float shine = 1-unit(age/.26f);
        const float r = strength(i);
        out.add("spell-aura", site(i), r*2.4f, r*1.78f, 0, shine, _light);
        out.add("spell-glint", site(i), r*(1.95f-shine), r*shine*1.56f, .2f, shine);
    }
}

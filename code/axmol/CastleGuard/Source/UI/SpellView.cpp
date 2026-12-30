#include "UI/SpellView.h"
#include "UI/JudgmentMotion.h"

#include <algorithm>
#include <chrono>

using namespace ax;

void SpellView::init(Node* battle, Node* projectiles)
{
    _skySeed = static_cast<uint32_t>(std::chrono::steady_clock::now().time_since_epoch().count());
    _sky.init(battle, 1);
    _floor.init(battle, 1);
    _air.init(battle, 4);
    _flight.init(projectiles, 4);
    _aim.init(battle, 4);
    _impacts.reserve(6);
    _hits.reserve(16);
}

void SpellView::layout(const Rect& field)
{
    clear();
    _field = field;
}

void SpellView::aim(ResearchSpellId id, const SpellLevel& level, Vec2 point, uint32_t castId)
{
    _selection = SpellBurst{id, level, {point.x,point.y}, CombatSource::Player, 0, castId};
    drawAim();
}

void SpellView::drawAim()
{
    if (!_selection) return;
    SpellMotion::Pose pose;
    SpellMotion(*_selection, _field, _skySeed).aim(pose, _aimAge);
    paint(pose, true);
    _aim.finish();
}

void SpellView::cancelAim()
{
    _selection.reset();
    _aimAge = 0;
    _aim.clear();
}

void SpellView::impact(const SpellBurst& burst)
{
    // 同帧补算到同一落点的多段只留最后一套碎光，战斗仍逐段结算。
    for (auto& recent : _impacts)
        if (recent.age == 0 && recent.burst.id == burst.id &&
            recent.burst.position.x == burst.position.x && recent.burst.position.y == burst.position.y)
        {
            recent.burst = burst;
            return;
        }
    if (_impacts.size() == 6) _impacts.erase(_impacts.begin());
    _impacts.push_back({burst, 0});
}

void SpellView::contact(SpellElement element, Vec2 point, float radius)
{
    if (_hits.size() == 16) return;
    for (const auto& hit : _hits)
        if ((point-hit.point).lengthSquared() < radius*radius) return;
    _hits.push_back({point, std::clamp(radius/25, .55f, 1.6f), 0, element});
}

void SpellView::paint(const SpellMotion::Pose& pose, bool aiming)
{
    for (size_t i = 0; i < pose.count; ++i)
    {
        const auto& p = pose.layers[i];
        auto& group = aiming ? _aim : p.plane == SpellMotion::Plane::Ground ? _floor :
                      p.plane == SpellMotion::Plane::Flight ? _flight : _air;
        group.draw(p.key, p.position, p.sx, p.sy, p.angle, p.opacity, p.tint);
    }
}

uint32_t SpellView::drawSky(const ResearchSpellCasts& casts)
{
    // 多段、叠放都只用一层天幕。新施放优先，同一次优先读取下一击的战斗时间。
    const SpellBurst* owner = nullptr;
    float timeFromHit = 0;
    auto consider = [&](const SpellBurst& burst, float time) {
        if ((!owner || burst.castId > owner->castId) && SpellMotion(burst, _field).judgment())
        {
            owner = &burst;
            timeFromHit = time;
        }
    };
    for (const auto& cast : casts.pending()) consider(cast.burst, -cast.remaining);
    for (auto it = _impacts.rbegin(); it != _impacts.rend(); ++it) consider(it->burst, it->age);
    if (owner)
    {
        SpellMotion::Pose pose;
        JudgmentMotion(*owner, _field, _skySeed).sky(pose, timeFromHit);
        for (size_t i = 0; i < pose.count; ++i)
        {
            const auto& p = pose.layers[i];
            _sky.draw(p.key, p.position, p.sx, p.sy, p.angle, p.opacity, p.tint);
        }
    }
    _sky.finish();
    return owner ? owner->castId : 0;
}

void SpellView::advance(float dt, const ResearchSpellCasts& casts, Vec2 origin)
{
    const auto skyOwner = drawSky(casts);
    SpellMotion::Pose pose;
    for (const auto& cast : casts.pending())
    {
        pose.count = 0;
        const SpellMotion motion(cast.burst, _field, _skySeed);
        if (cast.burst.castId != skyOwner && motion.judgment())
            JudgmentMotion(cast.burst, _field, _skySeed).afterglow(pose, -cast.remaining);
        else motion.prepare(pose, origin, cast.remaining);
        paint(pose);
    }
    // 先显示触点，再累计余光时间。低帧率下也保留真实生效帧。
    for (auto& effect : _impacts)
    {
        pose.count = 0;
        const SpellMotion motion(effect.burst, _field, _skySeed);
        if (effect.burst.castId != skyOwner && motion.judgment())
            JudgmentMotion(effect.burst, _field, _skySeed).afterglow(pose, effect.age);
        else motion.impact(pose, effect.age);
        paint(pose);
        effect.age += dt;
    }
    for (auto& hit : _hits)
    {
        const float life = 1-hit.age/.19f;
        const uint32_t tint = hit.element == SpellElement::Fire ? 0xffbd34 :
                              hit.element == SpellElement::Ice ? 0x84ffff : 0xc9aaff;
        _air.draw("spell-glint",hit.point,hit.size*(1.3f-life*.5f),hit.size*life,.5f,life,tint);
        hit.age += dt;
    }
    _hits.erase(std::remove_if(_hits.begin(), _hits.end(), [](const Hit& h) {
        return h.age >= .19f;
    }), _hits.end());
    _impacts.erase(std::remove_if(_impacts.begin(), _impacts.end(), [this](const Impact& b) {
        return b.age >= SpellMotion(b.burst, _field).duration();
    }), _impacts.end());
    _floor.finish();
    _air.finish();
    _flight.finish();
    if (_selection)
    {
        _aimAge += dt;
        drawAim();
    }
}

void SpellView::status(const ResearchEnemyStatus& state, Vec2 center, float radius, float phase)
{
    if (!state.frozen() && !state.shocked() && !state.burning()) return;
    SpellMotion::Pose pose;
    SpellMotion::status(pose, state, center, radius, phase);
    paint(pose);
}

void SpellView::clear()
{
    cancelAim();
    _impacts.clear();
    _hits.clear();
    _sky.clear();
    _floor.clear();
    _air.clear();
    _flight.clear();
}

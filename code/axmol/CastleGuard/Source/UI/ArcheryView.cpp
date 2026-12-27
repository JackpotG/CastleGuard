#include "UI/ArcheryView.h"
#include "Scene/KingdomLayout.h"
#include "UI/BattleHudLayout.h"
#include "UI/KingdomArt.h"
#include "UI/PanelArt.h"

#include <algorithm>
#include <cmath>

using namespace ax;
namespace
{
constexpr float IMPACT_DURATION = 0.15f;
}

void ArcheryView::init(Node* field)
{
    for (auto& effect : _guards) effect.init(field, 5);
    _guide = PanelArt::create();
    field->addChild(_guide, 1);
    for (auto& effect : _impacts)
    {
        effect.node = Node::create();
        field->addChild(effect.node, 4);
        effect.shards = KingdomArt::place(effect.node, "shot-impact");
        effect.light = KingdomArt::place(effect.node, "shot-star", 0, 0, 1);
    }
    clear();
}

void ArcheryView::layout(const Rect& bounds)
{
    _bounds = bounds;
    clear();
}

void ArcheryView::hideGuide() { _guide->setVisible(false); }

void ArcheryView::guide(const ArrowVolley& volley, const Rect& reserved)
{
    _guide->clear();
    _guide->setVisible(true);
    // 只略过会穿过状态字的短划。间距和命中点仍从原射路计算，避免整条引导线跳动。
    const auto drawDash = [&](const Vec2& start, const Vec2& end, const Color4F& color) {
        const Rect dashBounds(std::min(start.x, end.x) - 1.5f, std::min(start.y, end.y) - 1.5f,
                              std::abs(end.x - start.x) + 3.f, std::abs(end.y - start.y) + 3.f);
        if (reserved.size.width > 0 && reserved.intersectsRect(dashBounds)) return;
        _guide->line(start, end, color, 3.f);
    };
    const float spacing = volley.count > 2 ? 42.0f : 30.0f;
    for (int i = 0; i < volley.count; ++i)
    {
        const auto& path = volley.arrows[i];
        const Color4F color = path.damageable ? Color4F(0.55f, 1, 0.64f, .88f) : Color4F(1, 1, 1, .64f);
        constexpr float dash = 14.f;
        if (path.guideEnd >= 0)
        {
            // 从怪物脚边向弓倒排，最后一划伸到贴图下方，避免虚线间隔变成透明挡墙。
            for (float end = path.guideEnd + 4.f; end > 0; end -= spacing)
            {
                const auto tip = path.origin + path.direction * end;
                const auto tail = path.origin + path.direction * std::max(0.f, end - dash);
                if (_bounds.containsPoint(tail)) drawDash(tail, tip, color);
            }
            continue;
        }
        const float limit = _bounds.size.width + _bounds.size.height;
        for (float d = 30; d < limit; d += spacing)
        {
            const auto start = path.origin + path.direction * d;
            if (!_bounds.containsPoint(start)) break;
            drawDash(start, start + path.direction * dash, color);
        }
    }
}

void ArcheryView::Impact::paint() const
{
    // 箭尖接触时短亮，中心收束，碎光顺着这支箭的方向飞散。
    const float life = remaining / IMPACT_DURATION;
    light->setScale(.37f + .45f * life);
    light->setOpacity(static_cast<uint8_t>(255 * life * life));
    shards->setScale(.52f - .31f * life * life);
    shards->setOpacity(static_cast<uint8_t>(255 * life));
}

void ArcheryView::impact(MonsterInstanceId id, Vec2 contact, Vec2 travel, float radius, bool killed)
{
    Impact* slot = nullptr;
    for (auto& effect : _impacts)
    {
        if (effect.remaining <= 0) slot = &effect;
        else if (effect.target == id)
        {
            if (!killed) return;
            slot = &effect;
            break;
        }
    }
    if (!slot) return;
    slot->target = id;
    slot->remaining = IMPACT_DURATION;
    slot->node->setPosition(contact);
    slot->node->setRotation(AX_RADIANS_TO_DEGREES(std::atan2(travel.x, travel.y)));
    slot->node->setVisible(true);
    slot->node->setScale(std::clamp(radius / 15, .75f, 1.6f) * (killed ? 1.35f : .85f));
    slot->paint();
}

void ArcheryView::guardImpact(MonsterGuard::Impact hit, Vec2 center, float radius)
{
    auto slot = std::min_element(_guards.begin(), _guards.end(),
        [](const auto& a, const auto& b) { return a.remaining() < b.remaining(); });
    slot->play(hit, center, std::clamp(radius / 17, .7f, 1.7f));
}

void ArcheryView::advance(float delta)
{
    for (auto& effect : _guards) effect.advance(delta);
    for (auto& effect : _impacts)
    {
        if (effect.remaining <= 0) continue;
        effect.remaining -= delta;
        if (effect.remaining <= 0) effect.node->setVisible(false);
        else effect.paint();
    }
}

void ArcheryView::clear()
{
    for (auto& effect : _guards) effect.clear();
    hideGuide();
    for (auto& effect : _impacts)
    {
        effect.node->setVisible(false);
        effect.remaining = 0;
    }
}

void TutorialView::init(Node* parent, Node* battle)
{
    // 与敌人用同一个父节点。引导在地面上方、怪物下方，也不抢战场输入。
    _guidance = Node::create();
    battle->addChild(_guidance, 1);
    KingdomArt::place(_guidance, "guidance");
    _lesson = KingdomArt::label(_guidance, "", 0, 0, 26, Color4B(255, 247, 210, 255));
    _lesson->setOpacity(226);
    _guidance->setVisible(false);

    _back = Node::create();
    parent->addChild(_back, 8);
    KingdomArt::place(_back, "dispatch");
    _lead = KingdomArt::label(_back, "", 0, 13, 22);
    _line = KingdomArt::label(_back, "", 0, -13, 21, Color4B(248, 244, 216, 255));
    _back->setVisible(false);
}

void TutorialView::layout(const Rect& viewport)
{
    _guidance->setPosition(battle_hud_layout::guidanceCenter(viewport));
    _guidance->setScale(battle_hud_layout::headerScale(viewport.size));
    const auto slot = kingdom_layout::dispatch(viewport);
    _back->setScale(slot.size.width / 246.f);
    _back->setPosition(slot.getMidX(), slot.getMidY());
}

void TutorialView::show(const char* message, Placement placement)
{
    if (_shown == message && _placement == placement) return;
    _placement = placement;
    _shown = message;
    _guidance->setVisible(!_shown.empty() && placement == Placement::Field);
    _back->setVisible(!_shown.empty() && placement == Placement::Gate);
    if (_shown.empty()) return;
    if (placement == Placement::Field)
    {
        KingdomArt::fit(_lesson, _shown, 480);
        return;
    }
    // 小屏上按语义分行。短句居中，长句的第二行给出具体动作。
    for (const std::string_view separator : {" · ", "，", "。"})
    {
        const auto pos = _shown.find(separator);
        if (pos == std::string::npos || pos + separator.size() >= _shown.size()) continue;
        _lead->setPositionY(13);
        KingdomArt::fit(_lead, _shown.substr(0, pos), 226);
        KingdomArt::fit(_line, _shown.substr(pos + separator.size()), 226);
        return;
    }
    _lead->setPositionY(0);
    KingdomArt::fit(_lead, _shown, 226);
    _line->setString("");
}

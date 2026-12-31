#include "UI/StarRowView.h"

#include "Audio/SoundCue.h"
#include "UI/KingdomArt.h"
#include "UI/KingdomPanel.h"

#include <algorithm>

using namespace ax;

namespace
{
constexpr float NAME_Y = -StarRowView::RADIUS - 26;
constexpr float HINT_Y = -StarRowView::RADIUS - 53;
constexpr float MAX_FRAME = .05f;  // 切后台回来的大步长不让几声落位音叠在一起
}

bool StarRowView::init()
{
    if (!Node::init()) return false;
    for (auto& cell : _cells)
    {
        cell.badge = StarBadge::create(RADIUS);
        addChild(cell.badge, 1);
        cell.name = KingdomArt::label(this, "", 0, NAME_Y, 24, KingdomPanel::gold);
        cell.hint = KingdomArt::label(this, "", 0, HINT_Y, 18, KingdomPanel::pale);
        cell.badge->setVisible(false);
        cell.name->setVisible(false);
        cell.hint->setVisible(false);
    }
    return true;
}

void StarRowView::show(const std::vector<StarSlot>& slots, bool animate)
{
    _slots.assign(slots.begin(), slots.begin() + std::min<size_t>(slots.size(), _cells.size()));
    std::vector<bool> isNew;
    for (const auto& slot : _slots) isNew.push_back(animate && slot.state == StarSlot::State::New);
    _timeline.begin(std::move(isNew));
    for (size_t i = 0; i < _cells.size(); ++i)
    {
        const bool used = i < _slots.size();
        auto& cell = _cells[i];
        cell.badge->setVisible(used);
        cell.name->setVisible(used);
        cell.hint->setVisible(used);
        if (!used) continue;
        const auto& slot = _slots[i];
        const bool lit = slot.state != StarSlot::State::Missed;
        KingdomArt::fit(cell.name, slot.name, _spacing - 12);
        KingdomArt::fit(cell.hint, slot.hint, _spacing - 8);
        cell.name->setTextColor(lit ? KingdomPanel::gold : KingdomPanel::pale);
    }
    place();
    render();
}

void StarRowView::clear()
{
    _slots.clear();
    _timeline.begin({});
    for (auto& cell : _cells)
    {
        cell.badge->setVisible(false);
        cell.name->setVisible(false);
        cell.hint->setVisible(false);
    }
}

void StarRowView::setSpacing(float spacing)
{
    _spacing = spacing;
    place();
}

void StarRowView::place()
{
    const float count = static_cast<float>(_slots.size());
    for (size_t i = 0; i < _slots.size(); ++i)
    {
        const float x = (static_cast<float>(i) - (count - 1.f) * .5f) * _spacing;
        _cells[i].badge->setPosition(x, 0);
        _cells[i].name->setPosition(x, NAME_Y);
        _cells[i].hint->setPosition(x, HINT_Y);
    }
}

void StarRowView::render()
{
    for (size_t i = 0; i < _slots.size(); ++i)
    {
        auto& cell = _cells[i];
        const auto& slot = _slots[i];
        const bool lit = slot.state != StarSlot::State::Missed;
        const auto pose = _timeline.pose(i);
        cell.badge->draw(lit, lit ? pose : star_reveal::Pose{});
        // 新得的星落下前文字先不出，落下时随星显出；其余的一直在。
        const uint8_t reveal = static_cast<uint8_t>(255.f * pose.alpha);
        cell.name->setOpacity(slot.state == StarSlot::State::Missed ? 190 : reveal);
        cell.hint->setOpacity(slot.state == StarSlot::State::Missed ? 200 : static_cast<uint8_t>(reveal * .72f));
    }
}

void StarRowView::update(float dt)
{
    if (!animating()) return;
    _timeline.advance(std::min(dt, MAX_FRAME));
    for (const auto slot : _timeline.takeLanded())
        sound::interfaceCue(sound::star(_slots[slot].index));
    render();
}

bool StarRowView::finish()
{
    const bool was = animating();
    _timeline.finish();
    render();
    return was;
}

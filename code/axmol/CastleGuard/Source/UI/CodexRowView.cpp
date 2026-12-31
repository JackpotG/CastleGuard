#include "UI/CodexRowView.h"

#include "Battle/MonsterGuard.h"
#include "UI/IconFrames.h"
#include "UI/IconView.h"
#include "UI/KingdomArt.h"
#include "UI/KingdomPanel.h"
#include "UI/MonsterPortrait.h"
#include "UI/MonsterView.h"

#include <algorithm>

using namespace ax;

namespace
{
constexpr float PORTRAIT_SCALE = .3f;

struct Chip
{
    MonsterType type;
    bool collected;
};

std::vector<Chip> chipsOf(const CodexUpdate& update)
{
    const auto collected = [&](MonsterType type) {
        return std::find(update.newlyCollected.begin(), update.newlyCollected.end(), type) !=
               update.newlyCollected.end();
    };
    std::vector<Chip> chips;
    for (const auto type : update.newlySeen) chips.push_back({type, collected(type)});
    for (const auto type : update.newlyCollected)
    {
        const bool listed = std::any_of(chips.begin(), chips.end(), [&](const Chip& chip) { return chip.type == type; });
        if (!listed) chips.push_back({type, true});
    }
    return chips;
}
}  // namespace

void CodexRowView::clear()
{
    removeAllChildren();
    _count = 0;
    _reward = false;
}

float CodexRowView::height() const
{
    return _count == 0 ? 0.f : CHIP_HEIGHT + (_reward ? REWARD_HEIGHT : 0.f);
}

void CodexRowView::show(const CodexUpdate& update)
{
    clear();
    const auto chips = chipsOf(update);
    if (chips.empty()) return;
    const size_t shown = std::min(chips.size(), MAX_CHIPS);
    _count = shown;
    _reward = update.reward.any();

    const float top = height() * .5f;
    const float chipY = top - CHIP_HEIGHT * .5f;
    for (size_t i = 0; i < shown; ++i)
    {
        const float x = (static_cast<float>(i) - (static_cast<float>(shown) - 1.f) * .5f) * CHIP_WIDTH;
        const auto fit = portraitFit(chips[i].type);
        auto* view = MonsterView::create();
        addChild(view, 1);
        view->setPosition(x + fit.dx * PORTRAIT_SCALE, chipY + 10 - (fit.radius + fit.dy) * PORTRAIT_SCALE);
        view->show(chips[i].type, fit.radius * PORTRAIT_SCALE,
                   MonsterGuard::kindOf(chips[i].type) != MonsterGuard::Kind::None);
        // 收录是更完整的一步，用金色；只遇见用青灰。
        KingdomArt::label(this, chips[i].collected ? "新收录" : "新遇见", x, chipY - 36, 18,
                          chips[i].collected ? KingdomPanel::gold : KingdomPanel::pale);
    }
    if (chips.size() > shown)
        KingdomArt::label(this, "…", (static_cast<float>(shown) * .5f) * CHIP_WIDTH + 12, chipY, 26, KingdomPanel::pale);

    if (_reward)
    {
        // 首次收录奖励：只有配表里填了大于 0 的数值才出现，图标加带符号的数量。
        const float y = -height() * .5f + REWARD_HEIGHT * .5f;
        float x = -((update.reward.coins > 0 && update.reward.crystals > 0) ? 70.f : 0.f);
        const auto item = [&](const char* frame, int amount) {
            if (amount <= 0) return;
            auto* icon = IconView::create();
            icon->show(frame, 13);
            icon->setPosition(x - 24, y);
            addChild(icon, 1);
            KingdomArt::label(this, StringUtils::format("+%d", amount), x + 14, y, 22, KingdomPanel::ivory);
            x += 140;
        };
        item(IconFrames::RESULT_COIN, update.reward.coins);
        item(IconFrames::RESULT_CRYSTAL, update.reward.crystals);
    }
}

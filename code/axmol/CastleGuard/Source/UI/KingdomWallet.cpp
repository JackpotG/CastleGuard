#include "UI/KingdomWallet.h"
#include "UI/KingdomArt.h"

using namespace ax;

bool KingdomWallet::init()
{
    if (!Node::init()) return false;
    for (int i = 0; i < 2; ++i)
    {
        auto& counter = _counters[i];
        counter.root = Node::create();
        addChild(counter.root);
        KingdomArt::place(counter.root, "wallet");
        KingdomArt::place(counter.root, i ? "crystal" : "coin", -53, 0, 1);
        counter.text = KingdomArt::label(counter.root, "0", 14, 0, 26);
    }
    return true;
}

void KingdomWallet::layout(const std::array<Rect, 2>& slots)
{
    for (size_t i = 0; i < slots.size(); ++i)
    {
        auto* node = _counters[i].root;
        const auto& bounds = slots[i];
        node->setPosition(bounds.getMidX(), bounds.getMidY());
        node->setScale(std::min(bounds.size.width / 152, bounds.size.height / 42));
    }
}

Vec2 KingdomWallet::goldTarget() const
{
    auto* node = _counters[0].root;
    return node->getPosition() - Vec2(53 * node->getScaleX(), 0);
}

void KingdomWallet::setAmounts(long long gold, int crystals)
{
    auto format = [](long long value) {
        auto text = std::to_string(std::max(0LL, value));
        for (int i = int(text.size()) - 3; i > 0; i -= 3) text.insert(i, ",");
        return text;
    };
    KingdomArt::fit(_counters[0].text, format(gold), 96);
    KingdomArt::fit(_counters[1].text, format(crystals), 96);
}

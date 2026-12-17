#pragma once

#include "axmol.h"

#include <string>
#include <string_view>
#include <vector>

class IconView;

namespace IconSheet { struct Entry; }

// Places atlas glyphs for the game's outlined counters and rewards.
class NumberView : public ax::Node
{
public:
    enum class Style { WallHealth, Coins, Crystals, Pickup };
    static NumberView* create(Style style, ax::TextHAlignment alignment = ax::TextHAlignment::CENTER);

    void setString(std::string_view text);
    void setMaxWidth(float width);

private:
    void layoutGlyphs();

    Style _style = Style::WallHealth;
    ax::TextHAlignment _alignment = ax::TextHAlignment::CENTER;
    ax::Node* _text = nullptr;
    std::vector<IconView*> _glyphs;
    std::string _value;
    float _maxWidth = 0.0f;
};

namespace number_art
{
std::vector<IconSheet::Entry> sheetEntries();
}

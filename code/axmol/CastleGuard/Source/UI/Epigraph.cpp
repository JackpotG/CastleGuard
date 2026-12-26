#include "UI/Epigraph.h"
#include "UI/KingdomArt.h"
#include <algorithm>

using namespace ax;

std::string Epigraph::plain(std::string_view raw)
{
    const auto first = raw.find_first_not_of(" \t\r\n");
    if (first == raw.npos) return {};
    raw = raw.substr(first, raw.find_last_not_of(" \t\r\n") - first + 1);
    constexpr std::string_view left = "「", right = "」", stop = "。";
    if (raw.size() >= left.size() + right.size() && raw.substr(0, left.size()) == left &&
        raw.substr(raw.size() - right.size()) == right)
        raw = raw.substr(left.size(), raw.size() - left.size() - right.size());
    if (raw.size() >= stop.size() && raw.substr(raw.size() - stop.size()) == stop)
        raw.remove_suffix(stop.size());
    return std::string(raw);
}

bool Epigraph::init()
{
    if (!Node::init()) return false;
    setCascadeOpacityEnabled(true);
    setAnchorPoint({.5f, .5f});
    _line = KingdomArt::label(this, "", 0, 0, 18);
    return true;
}

void Epigraph::layout(std::string_view text, float width, Surface surface)
{
    const auto line = plain(text);
    setVisible(!line.empty());
    if (line.empty()) return setContentSize(Size::ZERO);

    const bool paper = surface == Surface::Paper;
    _line->setTextColor(paper ? Color4B(81, 58, 45, 255) : Color4B(208, 211, 202, 255));
    _line->setOpacity(160);
    _line->setString(line);
    _line->setAlignment(paper ? TextHAlignment::LEFT : TextHAlignment::RIGHT);
    _line->setDimensions(0, 0);
    const float available = std::max(1.f, width);
    if (_line->getContentSize().width > available) _line->setDimensions(available, 0);
    const float height = _line->getContentSize().height;
    setContentSize({available, height});
    _line->setAnchorPoint({paper ? 0.f : 1.f, .5f});
    _line->setPosition(paper ? 0.f : available, height * .5f);
}

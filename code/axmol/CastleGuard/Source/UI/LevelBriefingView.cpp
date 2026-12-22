#include "UI/LevelBriefingView.h"

#include "UI/PanelArt.h"

#include <algorithm>

using namespace ax;

namespace
{
constexpr float FADE_SECONDS = 0.6f;
constexpr float LINE_GAP = 8.0f;
constexpr float PADDING = 22.0f;
}  // namespace

void LevelBriefingView::init(Scene* scene)
{
    _layer = Node::create();
    _layer->setCascadeOpacityEnabled(true);  // 淡出时背板和文字一起变淡
    scene->addChild(_layer, 12);
    _bannerBack = PanelArt::create();
    _bannerBack->setCascadeOpacityEnabled(true);
    _layer->addChild(_bannerBack, 0);

    const auto makeLabel = [this](int size, const Color4B& color) {
        auto* label = Label::createWithSystemFont("", "Arial", static_cast<float>(size));
        label->setAlignment(TextHAlignment::CENTER);
        label->setTextColor(color);
        _layer->addChild(label, 1);
        return label;
    };
    _ruleTitle = makeLabel(34, Color4B(255, 214, 120, 255));
    _ruleSummary = makeLabel(24, Color4B(230, 236, 244, 255));
    _challengeTitle = makeLabel(28, Color4B(130, 222, 255, 255));
    _challengeSummary = makeLabel(24, Color4B(230, 236, 244, 255));
    _status = Label::createWithSystemFont("", "Arial", 22);
    _status->setTextColor(Color4B(235, 240, 248, 255));
    scene->addChild(_status, 7);
    hide();
}

void LevelBriefingView::layout(const Vec2& origin, const Size& visibleSize)
{
    _origin = origin;
    _visibleSize = visibleSize;
    _status->setPosition(Vec2(origin.x + visibleSize.width * 0.5f, origin.y + visibleSize.height - 62.0f));
    relayout();
}

void LevelBriefingView::show(const Briefing& briefing)
{
    if (briefing.empty())
    {
        hide();
        return;
    }
    const bool hasRule = !briefing.ruleName.empty();
    const bool hasChallenge = !briefing.challengeName.empty();
    _ruleTitle->setString(hasRule ? "战场规则 · " + briefing.ruleName : "");
    _ruleSummary->setString(briefing.ruleSummary);
    _challengeTitle->setString(hasChallenge ? "挑战 · " + briefing.challengeName : "");
    _challengeSummary->setString(briefing.challengeSummary);
    _ruleTitle->setVisible(hasRule);
    _ruleSummary->setVisible(hasRule);
    _challengeTitle->setVisible(hasChallenge);
    _challengeSummary->setVisible(hasChallenge);
    _bannerTimer = BANNER_SECONDS;
    _layer->setVisible(true);
    _layer->setOpacity(255);
    relayout();
}

void LevelBriefingView::hide()
{
    _bannerTimer = 0.0f;
    _layer->setVisible(false);
    setStatus("", false);
}

void LevelBriefingView::tick(float delta)
{
    if (_bannerTimer <= 0.0f)
        return;
    _bannerTimer -= delta;
    if (_bannerTimer <= 0.0f)
    {
        _layer->setVisible(false);
        return;
    }
    const float opacity = std::min(1.0f, _bannerTimer / FADE_SECONDS);
    _layer->setOpacity(static_cast<uint8_t>(255.0f * opacity));
}

void LevelBriefingView::setStatus(const std::string& line, bool failed)
{
    if (line == _statusShown && failed == _statusFailed)
        return;
    _statusShown = line;
    _statusFailed = failed;
    _status->setString(line);
    _status->setVisible(!line.empty());
    _status->setTextColor(failed ? Color4B(170, 176, 186, 255) : Color4B(235, 240, 248, 255));
}

// 把可见的几行从上到下排在屏幕中偏上的位置，背板按内容高度铺。
void LevelBriefingView::relayout()
{
    if (_visibleSize.width <= 0.0f)
        return;
    Label* lines[] = {_ruleTitle, _ruleSummary, _challengeTitle, _challengeSummary};
    const float width = std::min(680.0f, _visibleSize.width * 0.92f);
    for (auto* line : lines)
        line->setDimensions(width - PADDING * 2.0f, 0.0f);  // 先定宽，再读自动换行后的高度
    float height = PADDING * 2.0f - LINE_GAP;
    for (auto* line : lines)
        if (line->isVisible())
            height += line->getContentSize().height + LINE_GAP;

    const float centerX = _origin.x + _visibleSize.width * 0.5f;
    const float top = _origin.y + _visibleSize.height * 0.70f + height * 0.5f;
    _bannerBack->clear();
    const Vec2 low(centerX - width * 0.5f, top - height);
    const Vec2 high(centerX + width * 0.5f, top);
    _bannerBack->fill(low, high, Color4F(0.04f, 0.06f, 0.10f, 0.86f));
    _bannerBack->border(low, high, Color4F(0.86f, 0.70f, 0.38f, 0.95f), 2.5f);
    float y = top - PADDING;
    for (auto* line : lines)
    {
        if (!line->isVisible())
            continue;
        const float h = line->getContentSize().height;
        line->setPosition(Vec2(centerX, y - h * 0.5f));
        y -= h + LINE_GAP;
    }
}

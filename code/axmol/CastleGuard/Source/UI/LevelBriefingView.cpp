#include "UI/LevelBriefingView.h"

#include "UI/KingdomPanel.h"
#include "UI/KingdomArt.h"
#include "UI/BattleHudLayout.h"

#include <algorithm>

using namespace ax;

namespace
{
constexpr float FADE_SECONDS = 0.6f;
constexpr float LINE_GAP = 8.0f;
constexpr float PADDING = 24.0f;
constexpr float MIN_NOTE_SCALE = 21.0f / 24.0f;
constexpr float ORNAMENT_GAP = 18.0f;         // 给这条短线留的高度
}  // namespace

void LevelBriefingView::init(Scene* scene)
{
    _layer = Node::create();
    _layer->setCascadeOpacityEnabled(true);  // 淡出时压暗、背板和文字一起变淡
    scene->addChild(_layer, 12);
    _dim = PanelArt::create();
    _dim->setCascadeOpacityEnabled(true);
    _layer->addChild(_dim, 0);
    _bannerBack = PanelArt::create();
    _bannerBack->setCascadeOpacityEnabled(true);
    _layer->addChild(_bannerBack, 1);

    const auto makeLabel = [this](int size, const Color4B& color) {
        auto* label = KingdomArt::label(_layer, "", 0, 0, size, color);
        label->setAlignment(TextHAlignment::CENTER);
        return label;
    };
    _chapterTitle = makeLabel(22, KingdomPanel::pale);
    _levelTitle = makeLabel(40, Color4B(255, 232, 168, 255));
    _ruleTitle = makeLabel(28, Color4B(255, 214, 120, 255));
    _ruleSummary = makeLabel(22, KingdomPanel::ivory);
    _note = makeLabel(24, Color4B(153, 231, 233, 255));
    _statusPanel = Node::create();
    scene->addChild(_statusPanel, 7);
    KingdomArt::place(_statusPanel, "tag");
    _status = KingdomArt::label(_statusPanel, "", 0, 0, 21);
    _statusPanel->setVisible(false);
    hide();
}

void LevelBriefingView::layout(const Vec2& origin, const Size& visibleSize)
{
    _origin = origin;
    _visibleSize = visibleSize;
    const auto scale = battle_hud_layout::headerScale(visibleSize);
    _statusPanel->setScale(scale);
    _statusPanel->setPosition(origin.x + visibleSize.width * .5f + 185 * scale, origin.y + visibleSize.height - 42 * scale);
    relayout();
}

void LevelBriefingView::show(const Briefing& briefing)
{
    if (briefing.empty())
    {
        hide();
        return;
    }
    const bool hasChapter = !briefing.chapterName.empty();
    const bool hasRule = !briefing.ruleName.empty();
    _chapterTitle->setString(briefing.chapterName);
    _levelTitle->setString(briefing.levelName);
    _ruleTitle->setString(hasRule ? "战场规则 · " + briefing.ruleName : "");
    _ruleSummary->setString(briefing.ruleSummary);
    _chapterTitle->setVisible(hasChapter);
    _levelTitle->setVisible(!briefing.levelName.empty());
    _ruleTitle->setVisible(hasRule);
    _ruleSummary->setVisible(hasRule);
    _note->setString(briefing.note.empty() ? "" : "「" + briefing.note + "」");
    _note->setVisible(!briefing.note.empty());
    _bannerTimer = BANNER_SECONDS;
    _layer->setVisible(true);
    _layer->setOpacity(255);
    relayout();
}

void LevelBriefingView::hide()
{
    _bannerTimer = 0.0f;
    _layer->setVisible(false);
    setStatus("");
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

void LevelBriefingView::setStatus(const std::string& line)
{
    if (line == _statusShown)
        return;
    _statusShown = line;
    KingdomArt::fit(_status, line, 119);
    _statusPanel->setVisible(!line.empty());
}

// 把可见的几行从上到下排在屏幕中偏上的位置，背板按内容高度铺；背后再铺一层全屏压暗。
void LevelBriefingView::relayout()
{
    if (_visibleSize.width <= 0.0f)
        return;
    Label* lines[] = {_chapterTitle, _levelTitle, _ruleTitle, _ruleSummary, _note};
    // 两侧保留钟楼接管与法术按钮的位置，长题记在内衬中换行。
    const float width = std::min(630.f, _visibleSize.width - 188 * battle_hud_layout::headerScale(_visibleSize));
    const float textWidth = width - PADDING * 2.0f;
    for (auto* line : lines)
    {
        if (!line->isVisible()) continue;
        if (line == _note)
        {
            // 略长的题记连同句号和后引号一起缩排。低于可读字号时恢复原字号换行。
            line->setDimensions(0, 0);
            KingdomArt::fit(line, line->getString(), textWidth);
            if (line->getScale() >= MIN_NOTE_SCALE) continue;
            line->setScale(1);
        }
        line->setDimensions(textWidth, 0.0f);
    }
    const bool ornament = _levelTitle->isVisible() && (_ruleTitle->isVisible() || _note->isVisible());  // 只在后面还有规则时才需要分隔线
    float height = PADDING * 2.0f - LINE_GAP + (ornament ? ORNAMENT_GAP : 0.0f);
    for (auto* line : lines)
        if (line->isVisible())
            height += line->getContentSize().height * line->getScaleY() + LINE_GAP;

    _dim->clear();
    _dim->fill(_origin, _origin + Vec2(_visibleSize.width, _visibleSize.height), Color4F(0.02f, 0.03f, 0.06f, 0.5f));

    const float centerX = _origin.x + _visibleSize.width * 0.5f;
    const float top = _origin.y + _visibleSize.height * 0.65f + height * 0.5f;
    _bannerBack->clear();
    const Vec2 low(centerX - width * 0.5f, top - height);
    KingdomPanel::inset(_bannerBack, {low, {width, height}});
    _bannerBack->image("crest", {centerX - 20, top - 17, 40, 44});
    float y = top - PADDING;
    for (auto* line : lines)
    {
        if (!line->isVisible())
            continue;
        const float h = line->getContentSize().height * line->getScaleY();
        line->setPosition(Vec2(centerX, y - h * 0.5f));
        y -= h + LINE_GAP;
        if (line == _levelTitle && ornament)
        {
            // 关卡名下面一条金色短线，把名字和后面的规则说明隔开。
            const float lineY = y - ORNAMENT_GAP * 0.5f;
            KingdomPanel::divider(_bannerBack, {centerX, lineY}, width * .64f);
            y -= ORNAMENT_GAP;
        }
    }
}

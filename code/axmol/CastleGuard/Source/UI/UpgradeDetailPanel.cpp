#include "UI/UpgradeDetailPanel.h"

#include "UI/KingdomPanel.h"
#include "UI/GrowthLore.h"
#include "UI/KingdomArt.h"
#include "Progression/GameData.h"
#include "UI/IconView.h"
#include "UI/UpgradeVisuals.h"

#include <algorithm>
#include <utility>
#include <vector>

using namespace ax;

namespace
{
constexpr float CONTENT_PADDING = 14.0f;
constexpr float CONTENT_INSET = 18.0f;
constexpr float FOOTER_HEIGHT = 56.0f;
}

bool UpgradeDetailPanel::init()
{
    if (!Node::init()) return false;
    _frame = PanelArt::create();
    addChild(_frame);
    _content = ui::ScrollView::create();
    _content->setDirection(ui::ScrollView::Direction::VERTICAL);
    _content->setBounceEnabled(false);
    _content->setScrollBarWidth(3);
    _content->setScrollBarAutoHideEnabled(false);
    _content->setScrollBarColor(Color3B(173, 141, 82));
    addChild(_content);
    _title = KingdomArt::label(_content, "", 0, 0, 24, UpgradeVisuals::TEXT);
    _lore = KingdomArt::label(_content, "", 0, 0, 19, Color4B(244, 202, 129, 255));
    _lore->setAnchorPoint(Vec2(1, 1));
    _description = KingdomArt::label(_content, "", 0, 0, 17, UpgradeVisuals::MUTED);
    _current = KingdomArt::label(_content, "", 0, 0, 18, UpgradeVisuals::TEXT);
    _next = KingdomArt::label(_content, "", 0, 0, 18, UpgradeVisuals::GREEN);
    for (auto* label : {_title, _description, _current, _next}) label->setAnchorPoint(Vec2(0, 1));
    _loadout = Node::create();
    addChild(_loadout);
    _requirements = Node::create();
    _content->addChild(_requirements);
    _contentArt = PanelArt::create();
    _content->addChild(_contentArt);
    _costIcon = IconView::create();
    _costIcon->setPosition(Vec2(30, FOOTER_HEIGHT * .5f));
    addChild(_costIcon);
    _cost = KingdomArt::label(this, "", 0, 0, 24, UpgradeVisuals::TEXT);
    _cost->setAnchorPoint(Vec2(0, .5f));
    _purchaseButton = ui::Button::create();
    _purchaseButton->ignoreContentAdaptWithSize(false);
    _purchaseButton->setTitleFontName(KingdomArt::fontName());
    _purchaseButton->setTitleFontSize(21);
    _purchaseButton->setTitleColor(Color3B(UpgradeVisuals::TEXT));
    _buttonArt = PanelArt::create();
    _purchaseButton->addChild(_buttonArt, -1);
    _buttonStatus = IconView::create();
    _buttonStatus->setPosition(Vec2(24, 18));
    _buttonArt->addChild(_buttonStatus);
    _purchaseButton->addClickEventListener([this](Object*) { purchase(); });
    addChild(_purchaseButton);
    setVisible(false);
    return true;
}

void UpgradeDetailPanel::layout(const Vec2& position, float width, float maxHeight)
{
    setPosition(position);
    _width = width;
    _maxHeight = maxHeight;
    _purchaseButton->setContentSize(Size(std::min(216.0f, width * .43f), 36));
    _purchaseButton->setPosition(Vec2(width - _purchaseButton->getContentSize().width * .5f - 14, FOOTER_HEIGHT * .5f));
    _cost->setPosition(Vec2(54, FOOTER_HEIGHT * .5f));
    refresh();
}

void UpgradeDetailPanel::clearSelection()
{
    _id = -1;
    _externalPurchase = {};
    refresh();
}

void UpgradeDetailPanel::select(int id, bool skill)
{
    _externalPurchase = {};
    _id = id;
    _skill = skill;
    refresh();
}

bool UpgradeDetailPanel::isSelected(int id, bool skill) const
{
    return _id == id && _skill == skill;
}

void UpgradeDetailPanel::setPurchaseCallback(std::function<void(const PurchaseResult&)> callback)
{
    _purchaseCallback = std::move(callback);
}

namespace
{
void drawRequirements(Node* container, float width, const std::vector<std::pair<bool, std::string>>& requirements)
{
    container->removeAllChildren();
    float height = 0;
    for (const auto& [met, text] : requirements)
    {
        auto* row = Node::create();
        auto* icon = IconView::create();
        const auto color = met ? UpgradeVisuals::GREEN : UpgradeVisuals::WARNING;
        icon->setPosition(Vec2(8,-10));
        icon->show(UpgradeVisuals::statusFrame(met ? UpgradeVisuals::StatusIcon::Check : UpgradeVisuals::StatusIcon::Lock, 7),
            0.0f, Color4F(color));
        row->addChild(icon);
        auto* label = ui::Text::create(text, KingdomArt::fontName(), 16);
        label->setTextColor(color);
        label->setAnchorPoint(Vec2(0,1));
        label->setTextAreaSize(Size(width - 28, 0));
        label->setPosition(Vec2(26,0));
        row->addChild(label);
        row->setPosition(Vec2(0,-height));
        container->addChild(row);
        height += std::max(22.0f, label->getContentSize().height) + 3;
    }
    container->setContentSize(Size(width, height));
}

DetailContent upgradeContent(UpgradeId id)
{
    const auto& data = GameData::getInstance();
    const auto& definition = data.upgradeDefinition(id);
    const int level = definition.clampLevel(data.upgradeLevel(id));
    DetailContent content;
    content.lore = GrowthLore::shared().workshop(definition.key, false);
    content.complete = !definition.canUpgrade(level);
    content.ready = !content.complete && data.upgradePrerequisiteMet(id);
    content.cost = content.ready ? definition.costAtLevel(level) : 0;
    content.currency = definition.currency;
    content.title = definition.name;
    content.description = definition.description;
    if (definition.key == "senior_hunter")
        content.description += StringUtils::format("\n玩家 Lv.%d · 经验 %d / %d", data.experience().level(),
            data.experience().intoLevel(), data.experience().nextLevelCost());
    if (content.complete || content.ready)
    {
        content.current = StringUtils::format("当前 · %d 级\n", level) +
                          UpgradeVisuals::valueText(definition, level);
        if (content.ready)
            content.next = StringUtils::format("下一级 · %d 级\n", level + 1) +
                           UpgradeVisuals::valueText(definition, level + 1);
    }
    else
    {
        if (!definition.lockedDescription.empty()) content.description = definition.lockedDescription;
        if (definition.unlockStage > 0)
            content.addRequirement(data.highestClearedStage() + 1 >= definition.unlockStage,
                                   StringUtils::format("第 %d 关", definition.unlockStage));
        for (const auto& requirement : upgradeRequirements(definition))
            content.addRequirement(data.upgradeLevel(requirement.id) >= requirement.level,
                data.upgradeDefinition(requirement.id).name + StringUtils::format(" %d 级", requirement.level));
    }
    content.action = content.complete ? "已满级" : !content.ready ? "未解锁" : "升级";
    return content;
}

DetailContent skillContent(SkillId id)
{
    const auto& data = GameData::getInstance();
    const auto& definition = data.skillDefinition(id);
    DetailContent content;
    content.lore = GrowthLore::shared().workshop(definition.key, true);
    content.complete = data.isSkillUnlocked(id);
    content.ready = !content.complete && data.skillPrerequisiteMet(id) && definition.unlockStage == 0 && definition.unlockCost > 0;
    content.cost = content.ready ? definition.unlockCost : 0;
    content.currency = Currency::Crystals;
    content.title = definition.name;
    content.description = definition.description;
    if (!content.complete)
    {
        if (!definition.lockedDescription.empty()) content.description = definition.lockedDescription;
        for (const auto parent : skillRequirements(definition))
            content.addRequirement(data.isSkillUnlocked(parent), data.skillDefinition(parent).name);
        if (definition.unlockStage > 0)
            content.addRequirement(false, StringUtils::format("第 %d 关", definition.unlockStage));
    }
    content.action = content.complete ? "已解锁" : definition.unlockStage > 0 ? "随关卡解锁"
        : !content.ready ? "未解锁" : "解锁";
    return content;
}
}  // namespace

void UpgradeDetailPanel::refresh()
{
    setVisible(_id >= 0 && _width > 0);
    if (!isVisible()) return;
    const auto content = _skill ? skillContent(static_cast<SkillId>(_id)) : upgradeContent(static_cast<UpgradeId>(_id));
    const auto& economy = GameData::getInstance().economy();
    const int balance = content.currency == Currency::Coins ? economy.totalCoins() : economy.totalCrystals();
    render(content, balance, UpgradeVisuals::currencyFrame(content.currency, 11));
}

void UpgradeDetailPanel::present(const DetailContent& content, int balance, const std::string& icon,
                                 std::function<void()> purchase)
{
    _id = -1;
    _externalPurchase = std::move(purchase);
    setVisible(true);
    render(content, balance, icon);
}

void UpgradeDetailPanel::render(const DetailContent& content, int balance, const std::string& icon)
{
    const float contentWidth = _width - 2 * CONTENT_INSET;
    const bool affordable = balance >= content.cost;
    const bool enabled = content.ready && affordable;
    _title->setString(content.title);
    _lore->setString(content.lore);
    _lore->setVisible(!content.lore.empty());
    _description->setString(content.description);
    _current->setString(content.current);
    _next->setString(content.next);
    drawRequirements(_requirements, contentWidth, content.requirements);
    const bool showCost = !content.complete && content.cost > 0;
    if (showCost) _costIcon->show(icon, 11);
    else _costIcon->setVisible(false);
    _cost->setString(showCost ? std::to_string(content.cost) : "");
    _cost->setTextColor(content.ready && !affordable ? UpgradeVisuals::WARNING : UpgradeVisuals::TEXT);
    _purchaseButton->setTitleText(content.ready && !affordable ? "资源不足" : content.action);
    _purchaseButton->setTouchEnabled(enabled);
    UpgradeVisuals::drawButton(_buttonArt, _purchaseButton->getContentSize(), enabled);
    _buttonStatus->show(UpgradeVisuals::statusFrame(content.complete ? UpgradeVisuals::StatusIcon::Check
        : content.ready ? UpgradeVisuals::StatusIcon::Up : UpgradeVisuals::StatusIcon::Lock, 8),
        0.0f, Color4F(content.complete ? UpgradeVisuals::GREEN : UpgradeVisuals::MUTED));
    _loadout->removeAllChildren();
    _loadout->setContentSize(Size(contentWidth, 0));
    if (_id >= 0 && !_skill)
    {
        auto& data = GameData::getInstance();
        const auto& node = data.upgradeDefinition(static_cast<UpgradeId>(_id));
        if (node.spell.present() && data.upgradeLevel(node.id) > 0)
        {
            constexpr float slotGap = 8.0f;
            constexpr int slotCount = ResearchSpellLoadout::COUNT;
            const float buttonWidth = (contentWidth - (slotCount - 1) * slotGap) / slotCount;
            for (int slot = 0; slot < slotCount; ++slot)
            {
                auto* button = ui::Button::create();
                button->ignoreContentAdaptWithSize(false);
                button->setContentSize(Size(buttonWidth, 38));
                button->setTitleFontName(KingdomArt::fontName());
                button->setTitleFontSize(16);
                button->setTitleText(StringUtils::format(data.researchSpellSlot(node.spell.id) == slot ? "已携带 %d" : "携带至 %d", slot + 1));
                button->setAnchorPoint(Vec2(0, 1));
                button->setPosition(Vec2(slot * (buttonWidth + slotGap), 0));
                auto* art = PanelArt::create();
                UpgradeVisuals::drawButton(art, button->getContentSize(), true);
                button->addChild(art, -1);
                button->addClickEventListener([this, id = node.spell.id, slot](Object*) {
                    GameData::getInstance().equipResearchSpell(id, slot);
                    refresh();
                });
                _loadout->addChild(button);
            }
            _loadout->setContentSize(Size(contentWidth, 48));
        }
    }
    layoutContent(contentWidth);
}

void UpgradeDetailPanel::layoutContent(float width)
{
    _title->setDimensions(0, 0);
    if (_title->getContentSize().width > width - 8) _title->setDimensions(width - 8, 0);
    _description->setDimensions(width - 8, 0);
    // 题记和标题优先同行，长文另起一行并允许换行，购买按钮始终留在固定底栏。
    _lore->setDimensions(0, 0);
    const float titleH = _title->getContentSize().height;
    const float freeWidth = width - _title->getContentSize().width - 28;
    const bool separate = _lore->isVisible() && _lore->getContentSize().width > freeWidth;
    if (separate) _lore->setDimensions(width - 8, 0);
    const float loreH = _lore->isVisible() ? _lore->getContentSize().height : 0;
    const float headerH = separate ? titleH + loreH + 3 : std::max(titleH, loreH);
    for (auto* label : {_current, _next}) label->setDimensions((width - 40) * .5f, 0);
    const float descriptionH = _description->getString().empty() ? 0 : _description->getContentSize().height + 6;
    const bool hasComparison = !_current->getString().empty();
    const float comparisonH = hasComparison ? std::max(_current->getContentSize().height, _next->getContentSize().height) : 0;
    const float requirementsH = _requirements->getContentSize().height;
    const float requirementsGap = requirementsH > 0 ? 6 : 0;
    const float loadoutH = _loadout->getContentSize().height;
    // 已习得法术的三个携带位始终在购买栏上方，只有文案与数值随详情滚动。
    const float footerH = FOOTER_HEIGHT + loadoutH;
    _loadout->setPosition(Vec2(CONTENT_INSET, footerH - 4));
    _content->setPosition(Vec2(CONTENT_INSET, footerH));
    const float contentH = headerH + 5 + descriptionH + comparisonH + requirementsGap + requirementsH + 4;
    const float viewportH = std::min(contentH, std::max(1.f, _maxHeight - footerH - CONTENT_PADDING));
    const Size size(_width, footerH + viewportH + CONTENT_PADDING);
    setContentSize(size);
    _frame->clear();
    KingdomPanel::inset(_frame, Rect(Vec2::ZERO, size));
    _frame->line(Vec2(18, FOOTER_HEIGHT - 4), Vec2(_width - 18, FOOTER_HEIGHT - 4),
                     Color4F(.81f, .64f, .39f, .76f), 1);
    _content->setContentSize(Size(width, viewportH));
    _content->setScrollBarOpacity(contentH > viewportH ? 180 : 0);
    _content->setScrollBarAutoHideEnabled(contentH <= viewportH);
    _content->setInnerContainerSize(Size(width, contentH));
    _content->jumpToTop();
    float y = contentH;
    _title->setPosition(Vec2(0, y));
    _lore->setPosition(Vec2(width - 8, y - (separate ? titleH + 3 : (headerH - loreH) * .5f)));
    y -= headerH + 6;
    _description->setPosition(Vec2(0, y));
    y -= descriptionH;
    _current->setPosition(Vec2(0, y));
    _next->setPosition(Vec2((width + 40) * .5f, y));
    _contentArt->clear();
    if (!_next->getString().empty())
    {
        const Vec2 arrow(width * .5f, y - comparisonH * .5f);
        const Color4F color(UpgradeVisuals::BRASS);
        _contentArt->stamp(panel_art::COMPARE_ARROW, arrow, color);
    }
    y -= comparisonH + requirementsGap;
    _requirements->setPosition(Vec2(0, y));
}

void UpgradeDetailPanel::purchase()
{
    if (_externalPurchase)
    {
        auto confirm = _externalPurchase;
        confirm();
        return;
    }
    if (_id < 0) return;
    auto& data = GameData::getInstance();
    const auto result = _skill ? data.unlockSkill(static_cast<SkillId>(_id))
                               : data.purchaseUpgrade(static_cast<UpgradeId>(_id));
    if (_purchaseCallback) _purchaseCallback(result);
    else refresh();
}

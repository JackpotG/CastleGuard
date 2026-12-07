#include "UI/UpgradeDetailPanel.h"

#include "Progression/GameData.h"
#include "UI/UpgradeVisuals.h"

#include <algorithm>
#include <utility>
#include <vector>

using namespace ax;

bool UpgradeDetailPanel::init()
{
    if (!Node::init()) return false;
    _frame = DrawNode::create();
    addChild(_frame);
    _content = ui::ScrollView::create();
    _content->setDirection(ui::ScrollView::Direction::VERTICAL);
    _content->setBounceEnabled(false);
    _content->setScrollBarWidth(3);
    _content->setScrollBarAutoHideEnabled(false);
    _content->setScrollBarColor(Color3B(173, 141, 82));
    addChild(_content);
    const auto label = [&](float size, Node* parent) {
        auto* text = ui::Text::create("", "Arial", size);
        text->setAnchorPoint(Vec2(0, 1));
        text->setTextColor(UpgradeVisuals::TEXT);
        parent->addChild(text);
        return text;
    };
    _title = label(24, _content);
    _description = label(17, _content);
    _description->setTextColor(UpgradeVisuals::MUTED);
    _current = label(18, _content);
    _next = label(18, _content);
    _next->setTextColor(UpgradeVisuals::GREEN);
    _requirements = Node::create();
    _content->addChild(_requirements);
    _contentArt = DrawNode::create();
    _content->addChild(_contentArt);
    _costArt = DrawNode::create();
    addChild(_costArt);
    _cost = label(24, this);
    _cost->setAnchorPoint(Vec2(0, .5f));
    _purchaseButton = ui::Button::create();
    _purchaseButton->ignoreContentAdaptWithSize(false);
    _purchaseButton->setTitleFontName("Arial");
    _purchaseButton->setTitleFontSize(21);
    _purchaseButton->setTitleColor(Color3B(UpgradeVisuals::TEXT));
    _buttonArt = DrawNode::create();
    _purchaseButton->addChild(_buttonArt, -1);
    _purchaseButton->addClickEventListener([this](Object*) { purchase(); });
    addChild(_purchaseButton);
    return true;
}

void UpgradeDetailPanel::layout(const Vec2& position, const Size& size)
{
    setPosition(position);
    setContentSize(size);
    _frame->clear();
    UpgradeVisuals::drawFrame(_frame, Rect(Vec2::ZERO, size), Color4F(.105f, .15f, .135f, 1));
    _frame->drawLine(Vec2(18, 70), Vec2(size.width - 18, 70), Color4F(.32f, .34f, .27f, 1), 1);
    _content->setPosition(Vec2(18, 80));
    _content->setContentSize(Size(size.width - 36, size.height - 96));
    _purchaseButton->setContentSize(Size(std::min(216.0f, size.width * .43f), 48));
    _purchaseButton->setPosition(Vec2(size.width - _purchaseButton->getContentSize().width * .5f - 14, 34));
    _cost->setPosition(Vec2(54, 34));
    refresh();
}

void UpgradeDetailPanel::clearSelection()
{
    _id = -1;
    refresh();
}

void UpgradeDetailPanel::select(int id, bool skill)
{
    _id = id;
    _skill = skill;
    refresh();
    _content->jumpToTop();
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
        auto* icon = DrawNode::create();
        const auto color = met ? UpgradeVisuals::GREEN : UpgradeVisuals::WARNING;
        UpgradeVisuals::drawStatus(icon, met ? UpgradeVisuals::StatusIcon::Check : UpgradeVisuals::StatusIcon::Lock,
            Vec2(8,-10), 7, Color4F(color));
        row->addChild(icon);
        auto* label = ui::Text::create(text, "Arial", 16);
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

struct DetailContent
{
    std::string title = "选择节点";
    std::string description, current, next;
    std::vector<std::pair<bool, std::string>> requirements;
    std::string action = "选择节点";
    Currency currency = Currency::Coins;
    int cost = 0;
    bool ready = false;
    bool complete = false;

    void addRequirement(bool met, const std::string& text)
    {
        requirements.emplace_back(met, text);
    }
};

DetailContent upgradeContent(UpgradeId id)
{
    const auto& data = GameData::getInstance();
    const auto& definition = data.upgradeDefinition(id);
    const int level = definition.clampLevel(data.upgradeLevel(id));
    DetailContent content;
    content.complete = !definition.canUpgrade(level);
    content.ready = !content.complete && data.upgradePrerequisiteMet(id);
    content.cost = definition.costAtLevel(level);
    content.currency = definition.currency;
    content.title = definition.name + (definition.isInfinite() ? StringUtils::format("   %d / ∞", level)
        : StringUtils::format("   %d / %d", level, definition.maxLevel()));
    content.current = "当前\n" + UpgradeVisuals::valueText(definition, level);
    content.next = content.complete ? "" : "下一级\n" + UpgradeVisuals::valueText(definition, level + 1);
    if (definition.unlockStage > 0)
        content.addRequirement(data.highestClearedStage() + 1 >= definition.unlockStage,
                               StringUtils::format("第 %d 关", definition.unlockStage));
    for (const auto& requirement : upgradeRequirements(definition))
        content.addRequirement(data.upgradeLevel(requirement.id) >= requirement.level,
            data.upgradeDefinition(requirement.id).name + StringUtils::format(" %d 级", requirement.level));
    content.action = content.complete ? "已满级" : !content.ready ? "未解锁" : "升级";
    return content;
}

DetailContent skillContent(SkillId id)
{
    const auto& data = GameData::getInstance();
    const auto& definition = data.skillDefinition(id);
    DetailContent content;
    content.complete = data.isSkillUnlocked(id);
    content.ready = !content.complete && data.skillPrerequisiteMet(id) && definition.unlockStage == 0 && definition.unlockCost > 0;
    content.cost = definition.unlockCost;
    content.currency = Currency::Crystals;
    content.title = definition.name;
    content.description = definition.description;
    for (const auto parent : skillRequirements(definition))
        content.addRequirement(data.isSkillUnlocked(parent), data.skillDefinition(parent).name);
    if (definition.unlockStage > 0)
        content.addRequirement(content.complete, StringUtils::format("第 %d 关", definition.unlockStage));
    content.action = content.complete ? "已解锁" : definition.unlockStage > 0 ? "随关卡解锁"
        : !content.ready ? "未解锁" : "解锁";
    return content;
}
}  // namespace

void UpgradeDetailPanel::refresh()
{
    if (getContentSize().width <= 0) return;
    auto content = _id < 0 ? DetailContent{} : _skill ? skillContent(static_cast<SkillId>(_id))
                                                     : upgradeContent(static_cast<UpgradeId>(_id));
    const auto& economy = GameData::getInstance().economy();
    const int balance = content.currency == Currency::Coins ? economy.totalCoins() : economy.totalCrystals();
    const bool affordable = balance >= content.cost;
    const bool enabled = content.ready && affordable;
    _title->setString(content.title);
    _description->setString(content.description);
    _current->setString(content.current);
    _next->setString(content.next);
    if (content.complete) content.requirements.clear();
    drawRequirements(_requirements, _content->getContentSize().width, content.requirements);
    _costArt->clear();
    const bool showCost = _id >= 0 && !content.complete && content.cost > 0;
    if (showCost) UpgradeVisuals::drawCurrency(_costArt, content.currency, Vec2(30,34), 11);
    _cost->setString(showCost ? std::to_string(content.cost) : "");
    _cost->setTextColor(content.ready && !affordable ? UpgradeVisuals::WARNING : UpgradeVisuals::TEXT);
    _purchaseButton->setTitleText(content.ready && !affordable ? "资源不足" : content.action);
    _purchaseButton->setTouchEnabled(enabled);
    UpgradeVisuals::drawButton(_buttonArt, _purchaseButton->getContentSize(), enabled);
    UpgradeVisuals::drawStatus(_buttonArt, content.complete ? UpgradeVisuals::StatusIcon::Check
        : content.ready ? UpgradeVisuals::StatusIcon::Up : UpgradeVisuals::StatusIcon::Lock,
        Vec2(24,24), 8, Color4F(content.complete ? UpgradeVisuals::GREEN : UpgradeVisuals::MUTED));
    layoutContent();
}

void UpgradeDetailPanel::layoutContent()
{
    const float width = _content->getContentSize().width;
    for (auto* label : {_title, _description}) label->setTextAreaSize(Size(width - 8, 0));
    for (auto* label : {_current, _next}) label->setTextAreaSize(Size((width - 40) * .5f, 0));
    const float descriptionH = _description->getString().empty() ? 0 : _description->getContentSize().height + 6;
    const float comparisonH = std::max(_current->getContentSize().height, _next->getContentSize().height);
    const float contentH = std::max(_content->getContentSize().height,
        _title->getContentSize().height + descriptionH + comparisonH + _requirements->getContentSize().height + 28);
    _content->setScrollBarOpacity(contentH > _content->getContentSize().height ? 180 : 0);
    _content->setScrollBarAutoHideEnabled(contentH <= _content->getContentSize().height);
    _content->setInnerContainerSize(Size(width, contentH));
    float y = contentH;
    _title->setPosition(Vec2(0, y));
    y -= _title->getContentSize().height + 10;
    _description->setPosition(Vec2(0, y));
    y -= descriptionH;
    _current->setPosition(Vec2(0, y));
    _next->setPosition(Vec2((width + 40) * .5f, y));
    _contentArt->clear();
    if (!_next->getString().empty())
    {
        const Vec2 arrow(width * .5f, y - comparisonH * .5f);
        const Color4F color(UpgradeVisuals::BRASS);
        _contentArt->drawLine(arrow - Vec2(10,0), arrow + Vec2(10,0), color, 2);
        _contentArt->drawLine(arrow + Vec2(3,7), arrow + Vec2(10,0), color, 2);
        _contentArt->drawLine(arrow + Vec2(3,-7), arrow + Vec2(10,0), color, 2);
    }
    y -= comparisonH + 10;
    _requirements->setPosition(Vec2(0, y));
}

void UpgradeDetailPanel::purchase()
{
    if (_id < 0) return;
    auto& data = GameData::getInstance();
    const auto result = _skill ? data.unlockSkill(static_cast<SkillId>(_id))
                               : data.purchaseUpgrade(static_cast<UpgradeId>(_id));
    if (_purchaseCallback) _purchaseCallback(result);
    refresh();
}

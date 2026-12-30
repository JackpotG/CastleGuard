#include "Audio/SoundCue.h"
#include "UI/UpgradePanel.h"

#include "UI/KingdomPanel.h"
#include "UI/KingdomArt.h"
#include "UI/IconFrames.h"
#include "UI/IconView.h"
#include "UI/UpgradeDetailPanel.h"
#include "UI/UpgradeVisuals.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

using namespace ax;

namespace
{
constexpr float PANEL_PADDING         = 24.0f;
constexpr float SECTION_HEIGHT        = 40.0f;
using UpgradeVisuals::NODE_WIDTH;
using UpgradeVisuals::NODE_HEIGHT;
constexpr float NODE_ROW_HEIGHT       = 168.0f;
constexpr Vec2 ICON_POSITION(-3, 14);
using UpgradeVisuals::BADGE_POSITION;
constexpr float CLOSE_BUTTON_SIZE     = 64.0f;

ui::Text* addText(Node* parent, const std::string& text, float fontSize, const Vec2& anchor, int z = 2)
{
    auto* label = ui::Text::create(text, KingdomArt::fontName(), fontSize);
    label->setAnchorPoint(anchor);
    parent->addChild(label, z);
    return label;
}

}  // namespace

bool UpgradePanel::init()
{
    if (!Node::init())
    {
        return false;
    }

    _backdrop = PanelArt::create();
    addChild(_backdrop, 0);
    _panel = PanelArt::create();
    addChild(_panel, 1);

    _title = ui::Text::create("城堡工坊", KingdomArt::fontName(), 30);
    _title->setTextColor(UpgradeVisuals::TEXT);
    addChild(_title, 2);
    _details = UpgradeDetailPanel::create();
    _details->setPurchaseCallback([this](const PurchaseResult& result) {
        showResult(result);
        _details->refresh();
        refresh();
        if (result.purchased() && _purchaseCallback) _purchaseCallback();
    });
    addChild(_details, 3);
    const char* tabNames[] = {"基础属性", "法术研究", "城防强化"};
    const Section sections[] = {Section::Attributes, Section::Research, Section::Defense};
    for (size_t i = 0; i < _tabs.size(); ++i)
    {
        _tabs[i] = ui::Button::create();
        _tabs[i]->ignoreContentAdaptWithSize(false);
        _tabs[i]->setTitleFontName(KingdomArt::fontName());
        _tabs[i]->setTitleFontSize(20);
        _tabs[i]->setTitleColor(Color3B(UpgradeVisuals::TEXT));
        _tabs[i]->setTitleText(tabNames[i]);
        _tabArt[i] = PanelArt::create();
        _tabs[i]->addChild(_tabArt[i], -1);
        _tabs[i]->addClickEventListener([this, section = sections[i]](Object*) {
            sound::interfaceCue(sound::touch);
            switchSection(section);
        });
        addChild(_tabs[i], 3);
    }
    for (auto*& icon : _walletIcons)
    {
        icon = IconView::create();
        addChild(icon, 2);
    }
    for (auto*& label : _wallet)
    {
        label = addText(this, "", 21, Vec2(0, .5f));
        label->setTextColor(UpgradeVisuals::TEXT);
    }
    _feedback = ui::Text::create("", KingdomArt::fontName(), 21);
    _feedback->setTextColor(Color4B(255, 220, 120, 255));
    addChild(_feedback, 2);

    _scroll = ui::ScrollView::create();
    _scroll->setDirection(ui::ScrollView::Direction::VERTICAL);
    _scroll->setBounceEnabled(true);
    _scroll->setScrollBarWidth(4.0f);
    _scroll->setScrollBarAutoHideEnabled(false);
    _scroll->setScrollBarColor(Color3B(173, 141, 82));
    _scroll->setSwallowTouches(true);
    addChild(_scroll, 2);
    _tree = ui::Layout::create();
    _tree->setAnchorPoint(Vec2::ZERO);
    _scroll->addChild(_tree);

    _startButton = ui::Button::create();
    _startButton->ignoreContentAdaptWithSize(false);
    _startButton->setContentSize(Size(250.0f, 66.0f));
    _startButton->setTitleText("开始下一局");
    _startButton->setTitleFontName(KingdomArt::fontName());
    _startButton->setTitleFontSize(27.0f);
    _startButtonBg = PanelArt::create();
    UpgradeVisuals::drawButton(_startButtonBg, _startButton->getContentSize(), true);
    addChild(_startButtonBg, 2);
    _startButton->addClickEventListener([this](Object*) {
        if (_startRunCallback)
        {
            sound::interfaceCue(sound::touch);
            _startRunCallback();
        }
    });
    addChild(_startButton, 3);

    _closeButton = ui::Button::create();
    _closeButton->ignoreContentAdaptWithSize(false);
    _closeButton->setContentSize(Size(CLOSE_BUTTON_SIZE, CLOSE_BUTTON_SIZE));
    _closeButton->setAnchorPoint(Vec2(0.5f, 0.5f));
    auto* closeIcon = KingdomArt::place(_closeButton, "close", CLOSE_BUTTON_SIZE * .5f, CLOSE_BUTTON_SIZE * .5f);
    closeIcon->setScale(.47f);
    _closeButton->addClickEventListener([this](Object*) {
        sound::interfaceCue(sound::close);
        setVisible(false);
        if (_closeCallback) _closeCallback();
    });
    addChild(_closeButton, 3);

    auto* touchLayer = Node::create();
    addChild(touchLayer, 4);
    auto* dismiss = EventListenerTouchOneByOne::create();
    dismiss->setSwallowTouches(false);
    dismiss->onTouchBegan = [this](Touch* touch, Event*) {
        if (_dismissTouch || !isVisible() || !_details->isVisible() || !isBlankPoint(touch->getLocation()))
            return false;
        _dismissTouch = touch;
        return true;
    };
    dismiss->onTouchMoved = [this](Touch* touch, Event*) {
        if (touch == _dismissTouch && touch->getLocation().distanceSquared(touch->getStartLocation()) > 64.0f)
            _dismissTouch = nullptr;
    };
    dismiss->onTouchCancelled = [this](Touch*, Event*) { _dismissTouch = nullptr; };
    dismiss->onTouchEnded = [this](Touch* touch, Event*) {
        if (touch != _dismissTouch) return;
        _dismissTouch = nullptr;
        if (!isVisible() || !_details->isVisible() || !isBlankPoint(touch->getLocation())) return;
        sound::interfaceCue(sound::close);
        _details->clearSelection();
        _feedback->setString("");
        refresh();
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(dismiss, touchLayer);

    setVisible(false);
    return true;
}

void UpgradePanel::layout(const Vec2& origin, const Size& visibleSize)
{
    _lastOrigin = origin;
    _lastVisibleSize = visibleSize;
    const float panelW = std::min(650.0f, visibleSize.width * 0.92f);
    const float panelH = std::min(1020.0f, visibleSize.height * 0.94f);
    const Vec2 center(origin.x + visibleSize.width * 0.5f, origin.y + visibleSize.height * 0.5f);
    const Vec2 panelMin(center.x - panelW * 0.5f, center.y - panelH * 0.5f);
    const Vec2 panelMax(center.x + panelW * 0.5f, center.y + panelH * 0.5f);
    const bool facility = !_overview;

    _backdrop->clear();
    _backdrop->fill(origin, origin + Vec2(visibleSize.width, visibleSize.height),
                             Color4F(0.02f, 0.03f, 0.05f, facility ? 0.60f : 0.90f));
    _panel->clear();
    KingdomPanel::frame(_panel, Rect(panelMin, Size(panelW, panelH)));
    _title->setPosition(Vec2(center.x, panelMax.y - 37));
    for (size_t i = 0; i < _wallet.size(); ++i)
    {
        const Vec2 position(center.x - 112 + i * 132, panelMax.y - 78);
        _walletIcons[i]->setPosition(position);
        _walletIcons[i]->show(UpgradeVisuals::currencyFrame(i == 0 ? Currency::Coins : Currency::Crystals, 10));
        _wallet[i]->setPosition(position + Vec2(19, 0));
    }
    const Section sections[] = {Section::Attributes, Section::Research, Section::Defense};
    const float tabW = (panelW - 44) / 3;
    for (size_t i = 0; i < _tabs.size(); ++i)
    {
        _tabs[i]->setContentSize(Size(tabW, 43));
        _tabs[i]->setPosition(Vec2(panelMin.x + 18 + tabW * (i + .5f) + i * 4, panelMax.y - 123));
        _tabArt[i]->clear();
        const bool selected = _section == sections[i];
        KingdomPanel::tab(_tabArt[i], Rect(0, 0, tabW, 43), selected);
        _tabs[i]->setTitleColor(Color3B(selected ? KingdomPanel::ink : KingdomPanel::pale));
    }
    // 详情按实际内容收缩。最长的法术有七行对比和一排携带位，树本身可继续滚动。
    const float maxDetailH = std::clamp(panelH * .38f, 212.0f, 388.0f);
    const float footerH = facility ? 36.0f : 106.0f;
    _details->layout(panelMin + Vec2(16, footerH), panelW - 32, maxDetailH);
    _treeTop = panelMax.y - 155;
    _treeOrigin = panelMin + Vec2(PANEL_PADDING, footerH);
    rebuildTree(panelW - PANEL_PADDING * 2);

    _startButton->setPosition(Vec2(center.x, panelMin.y + 42.0f));
    _startButtonBg->setPosition(_startButton->getPosition() -
                                Vec2(_startButton->getContentSize().width * 0.5f,
                                     _startButton->getContentSize().height * 0.5f));
    _startButton->setVisible(!facility);
    _startButtonBg->setVisible(!facility);
    _closeButton->setVisible(facility);
    _closeButton->setPosition(panelMax - Vec2(CLOSE_BUTTON_SIZE * 0.5f + 6.0f,
                                             CLOSE_BUTTON_SIZE * 0.5f + 6.0f));
    _feedback->setFontSize(17);
    _feedback->setPosition(Vec2(center.x, panelMin.y + (facility ? 22.0f : 90.0f)));
    refresh();
}

void UpgradePanel::open()
{
    openAt(Section::All);
}

void UpgradePanel::openAt(Section section)
{
    _overview = section == Section::All;
    switchSection(section);
}

void UpgradePanel::switchSection(Section section)
{
    _section = section;
    _dismissTouch = nullptr;
    _details->clearSelection();
    _title->setString("城堡工坊");
    _feedback->setString("");
    if (_lastVisibleSize.width > 0.0f && _lastVisibleSize.height > 0.0f)
        layout(_lastOrigin, _lastVisibleSize);
    setVisible(true);
    _scroll->jumpToTop();
}

UpgradePanel::TreeNodeView UpgradePanel::createTreeNode(int id, bool skill, const Vec2& position)
{
    TreeNodeView node;
    node.id = id;
    node.skill = skill;
    node.graphic = PanelArt::create();
    node.graphic->setPosition(position);
    _tree->addChild(node.graphic, 1);
    node.icon = PanelArt::create();
    node.icon->setPosition(ICON_POSITION);
    node.graphic->addChild(node.icon);
    node.glyph = IconView::createCircular(panel_art::ICON_RADIUS);
    node.icon->addChild(node.glyph);
    node.rim = IconView::create();
    node.icon->addChild(node.rim, 1);
    node.status = IconView::create();
    node.status->setPosition(BADGE_POSITION);
    node.graphic->addChild(node.status);
    node.title = addText(_tree, "", 18, Vec2(.5f, .5f), 3);
    node.title->setPosition(position + Vec2(0, -32));
    node.level = addText(_tree, "", 13, Vec2(.5f, .5f), 3);
    node.level->setPosition(position + Vec2(43, 31));
    node.target = ui::Button::create();
    node.target->ignoreContentAdaptWithSize(false);
    node.target->setContentSize(Size(NODE_WIDTH, NODE_HEIGHT));
    node.target->setPosition(position);
    node.target->addClickEventListener([this, id, skill](Object*) { selectNode(id, skill); });
    _tree->addChild(node.target, 4);
    return node;
}

void UpgradePanel::rebuildTree(float contentWidth)
{
    _tree->removeAllChildren();
    _tracks.clear();
    const auto& data = GameData::getInstance();
    struct Track
    {
        const char* title;
        UpgradeTrack track;
        bool skill;
        bool visible;
        std::vector<int> ids;
        int maxRow = 0;
        float height = 0;
        float headingHeight = 0;
    };
    std::array<Track, 4> tracks{{
        {"城防研修", UpgradeTrack::Defense, false, _section == Section::All || _section == Section::Defense, {}},
        {"弓箭研修", UpgradeTrack::Bow, false, _section == Section::All || _section == Section::Attributes, {}},
        {"法力研修", UpgradeTrack::Magic, false, _section == Section::All || _section == Section::Research, {}},
        {"法术研习", UpgradeTrack::Magic, true, _section == Section::All || _section == Section::Research, {}},
    }};
    if (data.usesResearchTree()) tracks.back().visible = false;
    float naturalH = 20.0f;
    for (auto& track : tracks)
    {
        if (!track.visible) continue;
        if (track.skill)
        {
            for (int i = 0; i < static_cast<int>(SkillId::Count); ++i)
            {
                track.ids.push_back(i);
                track.maxRow = std::max(track.maxRow, data.skillDefinition(static_cast<SkillId>(i)).treeRow);
            }
        }
        else
        {
            for (const auto& node : data.upgradeDefinitions())
            {
                if (node.track != track.track) continue;
                track.ids.push_back(static_cast<int>(node.id));
                track.maxRow = std::max(track.maxRow, node.treeRow);
            }
        }
        track.headingHeight = _section == Section::All || _section == Section::Research ? SECTION_HEIGHT : 8;
        track.height = track.headingHeight + (track.maxRow + 1) * NODE_ROW_HEIGHT + 12.0f;
        naturalH += track.height;
    }
    _tree->setContentSize(Size(contentWidth, naturalH));
    float y = naturalH;
    for (const auto& track : tracks)
    {
        if (!track.visible) continue;
        TreeTrackView view;
        view.top = y;
        view.bottom = y - track.height;
        view.connector = PanelArt::create();
        _tree->addChild(view.connector, 0);
        view.heading = addText(_tree, track.title, 21.0f, Vec2(0.0f, 0.5f));
        view.heading->setTextColor(Color4B(195, 173, 125, 255));
        view.heading->setPosition(Vec2(12.0f, y - SECTION_HEIGHT * 0.5f));
        view.heading->setVisible(track.headingHeight == SECTION_HEIGHT);
        y -= track.headingHeight;
        for (const int id : track.ids)
        {
            const int row = track.skill ? data.skillDefinition(static_cast<SkillId>(id)).treeRow
                                        : data.upgradeDefinition(static_cast<UpgradeId>(id)).treeRow;
            const float x = track.skill ? data.skillDefinition(static_cast<SkillId>(id)).treeX
                                        : data.upgradeDefinition(static_cast<UpgradeId>(id)).treeX;
            const Vec2 position(contentWidth * x, y - 62.0f - row * NODE_ROW_HEIGHT);
            view.nodes.push_back(createTreeNode(id, track.skill, position));
        }
        if (track.ids.empty())
        {
            auto* empty = addText(_tree, "暂无研修项目", 20.0f, Vec2(.5f, .5f));
            empty->setPosition(Vec2(contentWidth * .5f, y - 80.0f));
        }
        y = view.bottom;
        _tracks.push_back(std::move(view));
    }
}

void UpgradePanel::layoutTreeViewport()
{
    const float detailHeight = _details->isVisible() ? _details->getContentSize().height : 0;
    const float bottom = _treeOrigin.y + detailHeight + 14;
    const auto treeSize = _tree->getContentSize();
    const Size viewport(treeSize.width, std::max(80.0f, _treeTop - bottom));
    const float innerHeight = std::max(viewport.height, treeSize.height);
    const float offsetFromTop = _scroll->getInnerContainerPosition().y +
                                _scroll->getInnerContainerSize().height - _scroll->getContentSize().height;
    _scroll->stopAutoScroll();
    _scroll->setContentSize(viewport);
    _scroll->setPosition(Vec2(_treeOrigin.x, bottom));
    _scroll->setScrollBarPositionFromCorner(Vec2(3, 3));
    _scroll->setScrollBarOpacity(innerHeight > viewport.height ? 180 : 0);
    _scroll->setScrollBarAutoHideEnabled(innerHeight <= viewport.height);
    _scroll->setInnerContainerSize(Size(viewport.width, innerHeight));
    _tree->setPosition(Vec2(0, innerHeight - treeSize.height));
    const float scrollRange = innerHeight - viewport.height;
    _scroll->setInnerContainerPosition(Vec2(0, std::clamp(offsetFromTop, 0.0f, scrollRange) - scrollRange));
}

bool UpgradePanel::isBlankPoint(const Vec2& worldPoint) const
{
    const Vec2 point = convertToNodeSpace(worldPoint);
    const auto contains = [&](const Node* node) {
        return node->isVisible() && node->getBoundingBox().containsPoint(point);
    };
    if (contains(_details) || contains(_closeButton) || contains(_startButton) ||
        std::any_of(_tabs.begin(), _tabs.end(), contains))
        return false;
    if (!contains(_scroll)) return true;

    const Vec2 treePoint = _tree->convertToNodeSpace(worldPoint);
    for (const auto& track : _tracks)
        for (const auto& node : track.nodes)
            if (node.target->getBoundingBox().containsPoint(treePoint)) return false;
    return true;
}

void UpgradePanel::refresh()
{
    layoutTreeViewport();
    const auto& economy = GameData::getInstance().economy();
    _title->setString(StringUtils::format("城堡工坊 · %d级", GameData::getInstance().experience().level()));
    _wallet[0]->setString(std::to_string(economy.totalCoins()));
    _wallet[1]->setString(std::to_string(economy.totalCrystals()));
    for (auto& track : _tracks)
        for (auto& node : track.nodes)
            if (node.skill) refreshSkillNode(node);
            else refreshUpgradeNode(node);

    const auto& data = GameData::getInstance();
    const Color4F active(.65f,.56f,.35f,1), locked(.29f,.34f,.30f,1);
    const auto drawConnections = [&](PanelArt* layer, const std::vector<TreeNodeView*>& nodes,
        const std::vector<TreeConnections::Edge>& edges, const std::vector<Color4F>& colors,
        const std::vector<ui::Text*>& extraLabels, ConnectionCache& cache, float top, float bottom) {
        if (!layer) return;
        layer->clear();
        std::vector<TreeConnections::Rect> bodies, labels;
        std::vector<float> signature;
        const auto appendLabel = [&](ui::Text* text, const TreeConnections::Rect* body) {
            if (!text || !text->isVisible() || text->getString().empty()) return;
            const auto r = text->getBoundingBox();
            const TreeConnections::Rect box{r.getMinX(),-r.getMaxY(),r.getMaxX(),-r.getMinY()};
            if (body && box.left >= body->left && box.right <= body->right && box.top >= body->top && box.bottom <= body->bottom) return;
            labels.push_back(box);
        };
        for (const auto* node : nodes)
        {
            const auto p = node->graphic->getPosition();
            // 名称和角标属于节点卡片内部，连接端口由同一块可见卡片的边界确定。
            bodies.push_back({p.x-NODE_WIDTH*.5f,-p.y-NODE_HEIGHT*.5f,p.x+NODE_WIDTH*.5f,-p.y+NODE_HEIGHT*.5f});
            for (auto* text : {node->title,node->level}) appendLabel(text,&bodies.back());
        }
        for (auto* label : extraLabels) appendLabel(label,nullptr);
        const auto size = _tree->getContentSize();
        for (const auto& boxes : {bodies,labels})
        {
            signature.push_back(static_cast<float>(boxes.size()));
            for (const auto r : boxes) signature.insert(signature.end(),{r.left,r.top,r.right,r.bottom});
        }
        signature.insert(signature.end(),{size.width,size.height});
        for (const auto edge : edges) signature.insert(signature.end(),{static_cast<float>(edge.from),static_cast<float>(edge.to)});
        if (signature != cache.geometry)
        {
            cache.geometry = std::move(signature);
            TreeConnections::Rect bounds{4,-top,size.width-4,-bottom};
            cache.routes = TreeConnections::route(bodies,edges,labels,bounds);
            if (std::any_of(cache.routes.begin(),cache.routes.end(),[](const auto& path){return path.points.empty();}))
                AXLOGW("[Progression][Research] tree connector blocked by dense node labels");
        }
        for (size_t i=0;i<cache.routes.size();++i)
        {
            for (const auto& stroke : cache.routes[i].strokes)
                for (size_t j=1;j<stroke.size();++j)
                    layer->line(Vec2(stroke[j-1].x,-stroke[j-1].y),Vec2(stroke[j].x,-stroke[j].y),colors[i],2.0f);
            const auto& points = cache.routes[i].points;
            if (points.empty()) continue;
            for (const auto point : {points.front(), points.back()})
                layer->stamp(panel_art::LINK_JOINT, Vec2(point.x, -point.y), colors[i]);
        }
    };

    for (auto& track : _tracks)
    {
        std::vector<TreeNodeView*> views;
        std::vector<TreeConnections::Edge> edges;
        std::vector<Color4F> colors;
        for (auto& node : track.nodes) views.push_back(&node);
        for (size_t i = 0; i < views.size(); ++i)
        {
            const auto append = [&](int parentId, bool met) {
                const auto parent = std::find_if(views.begin(), views.end(), [&](const auto* node) { return node->id == parentId; });
                if (parent == views.end()) return;
                edges.push_back({static_cast<int>(parent - views.begin()), static_cast<int>(i)});
                colors.push_back(met ? active : locked);
            };
            if (views[i]->skill)
            {
                const auto id = static_cast<SkillId>(views[i]->id);
                for (const auto parent : skillRequirements(data.skillDefinition(id)))
                    append(static_cast<int>(parent), data.isSkillUnlocked(parent));
            }
            else
            {
                const auto id = static_cast<UpgradeId>(views[i]->id);
                for (const auto& requirement : upgradeRequirements(data.upgradeDefinition(id)))
                    append(static_cast<int>(requirement.id), data.upgradeLevel(requirement.id) >= requirement.level);
            }
        }
        drawConnections(track.connector, views, edges, colors, {track.heading}, track.connections, track.top, track.bottom);
    }
}

void UpgradePanel::refreshUpgradeNode(TreeNodeView& node)
{
    const auto& data = GameData::getInstance();
    const auto id = static_cast<UpgradeId>(node.id);
    const auto& definition = data.upgradeDefinition(id);
    const int level = definition.clampLevel(data.upgradeLevel(id));
    node.title->setString(definition.name);
    node.level->setString(definition.isInfinite() ? "∞" : std::to_string(level));
    if (!definition.canUpgrade(level))
    {
        drawNode(node, NodeState::Completed);
    }
    else if (!data.upgradePrerequisiteMet(id))
    {
        drawNode(node, NodeState::Locked);
    }
    else
    {
        const bool coins = definition.currency == Currency::Coins;
        const int cost = definition.costAtLevel(level);
        const bool affordable = (coins ? data.economy().totalCoins() : data.economy().totalCrystals()) >= cost;
        drawNode(node, NodeState::Available, affordable);
    }
}

void UpgradePanel::refreshSkillNode(TreeNodeView& node)
{
    const auto& data = GameData::getInstance();
    const auto id = static_cast<SkillId>(node.id);
    const auto& definition = data.skillDefinition(id);
    const bool unlocked = data.isSkillUnlocked(id);
    node.title->setString(definition.name);
    node.level->setString("");
    const bool purchasable = !unlocked && data.skillPrerequisiteMet(id) && definition.unlockStage == 0 && definition.unlockCost > 0;
    drawNode(node, unlocked ? NodeState::Completed : purchasable ? NodeState::Available : NodeState::Locked,
             data.economy().totalCrystals() >= definition.unlockCost);
}

void UpgradePanel::drawNode(TreeNodeView& node, NodeState state, bool affordable)
{
    Color4B text;
    const auto line = UpgradeVisuals::drawNodeFrame(node.graphic, state, affordable,
                                                    _details->isSelected(node.id, node.skill), text);
    node.icon->clear();
    node.icon->stamp(panel_art::ICON_BACK, Vec2::ZERO, Color4F(.08f, .13f, .11f, 1));
    node.glyph->show(UpgradeVisuals::iconFrame(node.id, node.skill), panel_art::ICON_RADIUS);
    node.rim->show(panel_art::ICON_RIM, 0.0f, line);
    node.title->setTextColor(text);
    if (state == NodeState::Locked || node.skill || state == NodeState::Completed)
    {
        node.level->setVisible(false);
        node.status->show(UpgradeVisuals::statusFrame(state == NodeState::Locked ? UpgradeVisuals::StatusIcon::Lock
            : state == NodeState::Completed ? UpgradeVisuals::StatusIcon::Check : UpgradeVisuals::StatusIcon::Up, 6),
            0.0f, line);
    }
    else
    {
        node.level->setVisible(true);
        node.status->setVisible(false);
    }
    node.level->setTextColor(UpgradeVisuals::TEXT);
    node.target->setTouchEnabled(true);
}

void UpgradePanel::selectNode(int id, bool skill)
{
    _feedback->setString("");
    sound::interfaceCue(sound::touch);
    _details->select(id, skill);
    refresh();
    for (const auto& track : _tracks)
    {
        const auto selected = std::find_if(track.nodes.begin(), track.nodes.end(), [&](const auto& node) {
            return node.id == id && node.skill == skill;
        });
        if (selected == track.nodes.end()) continue;
        const float cardBottom = selected->graphic->getPositionY() + _tree->getPositionY() - NODE_HEIGHT * .5f;
        const float offset = _scroll->getInnerContainerPosition().y;
        if (cardBottom + offset < 4)
            _scroll->setInnerContainerPosition(Vec2(0, std::min(0.0f, 4 - cardBottom)));
        break;
    }
}

void UpgradePanel::showResult(const PurchaseResult& result)
{
    sound::interfaceCue(result.purchased() ? sound::upgrade : sound::denied);
    switch (result.status)
    {
    case PurchaseStatus::Purchased:
        _feedback->setString("升级成功");
        _feedback->setTextColor(Color4B(125, 240, 160, 255));
        break;
    case PurchaseStatus::InsufficientFunds:
        _feedback->setString(result.currency == Currency::Coins ? "金币不足" : "水晶不足");
        _feedback->setTextColor(Color4B(255, 145, 120, 255));
        break;
    case PurchaseStatus::MaxLevel:
        _feedback->setString("这一条成长分支已经满级");
        break;
    case PurchaseStatus::AlreadyUnlocked:
        _feedback->setString("这个技能已经解锁");
        break;
    case PurchaseStatus::PrerequisiteLocked:
        _feedback->setString("请先解锁前置技能");
        break;
    default:
        _feedback->setString("配置异常，购买未执行");
        _feedback->setTextColor(Color4B(255, 145, 120, 255));
        break;
    }
}

GuideSpot UpgradePanel::spot(GuideTarget target) const
{
    using T = GuideTarget;
    if (target == T::LeaveShop) return GuideSpot::control(_closeButton);
    if (target == T::Research || target == T::Defense)
    {
        const auto section = target == T::Research ? Section::Research : Section::Defense;
        return _section == section ? GuideSpot::done() : GuideSpot::control(_tabs[int(section)-1]);
    }
    if (target == T::Price || target == T::Loadout)
        return _details->isVisible() ? GuideSpot::control(_details) : GuideSpot{};
    const char* key = target == T::Strength ? "arrow_damage" : target == T::Fireball ? "fireball" : "wall_health";
    const auto& data = GameData::getInstance();
    for (const auto& track : _tracks)
        for (const auto& node : track.nodes)
        {
            if (node.skill || data.upgradeDefinition(static_cast<UpgradeId>(node.id)).key != key) continue;
            if (_details->isSelected(node.id, false)) return GuideSpot::done();
            const auto hit = GuideSpot::control(node.target);
            const auto view = GuideSpot::control(_scroll).area;
            // 列表被拖走时允许滚回对应节点，不能把被裁掉的按钮当成可点区域。
            if (hit.area.getMinY() < view.getMinY() || hit.area.getMaxY() > view.getMaxY())
            {
                _scroll->jumpToTop();
                const auto visible = GuideSpot::control(node.target);
                if (visible.area.getMinY() < view.getMinY()) return {};
                return visible;
            }
            return hit;
        }
    return {};
}

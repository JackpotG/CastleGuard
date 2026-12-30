#include "UI/OathView.h"
#include "UI/OathLayout.h"
#include "UI/KingdomPanel.h"
#include "UI/KingdomArt.h"
#include "UI/UpgradeDetailPanel.h"
#include "UI/IconView.h"
#include "UI/IconFrames.h"
#include "UI/OathArt.h"
#include "UI/WatchIllustration.h"
#include <cinttypes>

using namespace ax;
using namespace oath;
namespace V = UpgradeVisuals;

void oath_art::showIcon(IconView* icon, const std::string& frame, float radius)
{
    // 结算、关闭和三选一图案以原始尺寸登记，只有成长图标带有参考半径。
    const auto* entry=IconSheet::find(frame);
    icon->show(frame,entry && entry->reference==1 ? radius/entry->half : radius);
}

namespace
{
Label* caption(Node* parent,const std::string& text,Vec2 position,int size,Color4B color=V::TEXT)
{
    auto* l=KingdomArt::label(parent,text,position.x,position.y,size,color,3);
    return l;
}
IconView* glyph(Node* parent,const std::string& frame,Vec2 position,float radius)
{
    auto* icon=IconView::create();
    parent->addChild(icon,2);
    icon->setPosition(position);
    oath_art::showIcon(icon,frame,radius);
    return icon;
}
}

void OathView::init(Scene* scene,std::function<void(Input)> callback)
{
    _send=std::move(callback);
    _panel=Node::create();
    scene->addChild(_panel,105);
    _pageRoot=Node::create();
    _panel->addChild(_pageRoot);
    _details=UpgradeDetailPanel::create();
    _details->layout({-309,-473},618,234);
    _panel->addChild(_details,4);
    _hud=Node::create();
    scene->addChild(_hud,18);
    int index=0;
    for(auto action : {Command::Toggle,Command::Invoke,Command::ReturnCity})
    {
        auto& c=_controls[index++];
        c.action=action;
        auto* art=PanelArt::create();
        c.root=art;
        _hud->addChild(art);
        art->stamp(panel_art::ICON_BACK,{},Color4F(.08f,.13f,.11f,.94f));
        art->stamp(panel_art::ICON_RIM,{},V::BRASS);
        c.icon=glyph(art,oath_art::BELL,{},20);
        c.text=caption(art,"",{0,-36},16);
        c.text->enableOutline(Color4B(17,26,24,255),2);
    }
    _status=caption(_hud,"",{143,-199},18,V::TEXT);
    _status->enableOutline(Color4B(17,26,24,255),2);
    _hud->setVisible(false);
    close();
}
void OathView::layout(Rect v)
{
    _hud->setPosition(v.getMinX(),v.getMaxY());
    _hud->setScale(v.size.width/720);
    _panel->setPosition(v.getMidX(),v.getMidY());
    _panel->setScale(std::min({1.f,v.size.width*.92f/650,v.size.height*.94f/1020}));
}
void OathView::activate(Input input)
{
    using C=Command;
    switch(input.command)
    {
    case C::Growth: _growth=input.item; _prayer=false; break;
    case C::Page: _growth=-1; _page=input.item; break;
    case C::Part: _growth=-1; _part=input.item; break;
    case C::Branch: _growth=-1; _branch=input.item; _node=0; _prayer=false; break;
    case C::Miracle: _growth=-1; _node=input.item; _prayer=false; break;
    case C::Prayer: _growth=-1; _prayer=true; break;
    case C::Stage: _repeat=input.item; break;
    case C::Route: _repeatMode=input.item!=0; break;
    case C::Tactics: _tactics=!_tactics; break;
    default: break;
    }
    _send(input);
}
void OathView::target(Vec2 center,Size size,Input input)
{
    using T = GuideTarget;
    auto key = T::None;
    if (input.command == Command::Close) key = T::LeaveTower;
    if (input.command == Command::Part && input.item == Ring) key = T::Drive;
    if (input.command == Command::Prayer) key = T::Pray;
    if (key != T::None) _targets[key] = {center - size * .5f, size};
    auto* button=ui::Button::create();
    button->ignoreContentAdaptWithSize(false);
    button->setContentSize(size);
    button->setPosition(center);
    button->addClickEventListener([this,input](Object*) { activate(input); });
    _pageRoot->addChild(button,4);
}
void OathView::label(const std::string& text,float x,float y,int size,Color4B color)
{
    auto* l=caption(_pageRoot,text,{x,y},size,color);
    if(l->getContentSize().width>596) l->setScale(596/l->getContentSize().width);
}
void OathView::button(const std::string& text,float x,float y,float w,Input input,const std::string& icon,bool enabled)
{
    const Size size(w,58);
    auto* art=PanelArt::create();
    _pageRoot->addChild(art,1);
    art->setPosition(x-w/2,y-29);
    using Style = KingdomPanel::Button;
    const bool action = input.command == Command::Advance || input.command == Command::Repeat ||
                        input.command == Command::Watch || input.command == Command::Prayer ||
                        input.command == Command::Answer || input.command == Command::DismissReceipt;
    const Style style = !enabled ? Style::Disabled : input.command == Command::Stop ? Style::Danger :
                        action ? Style::Primary : Style::Secondary;
    KingdomPanel::button(art, Rect(Vec2::ZERO, size), style);
    if (!icon.empty()) glyph(_pageRoot,icon,{x-w/2+43,y},18);
    label(text,x+(icon.empty()?0:16),y,20,enabled?V::TEXT:V::MUTED);
    if(enabled) target({x,y},size,input);
}
void OathView::card(Vec2 center,const std::string& name,const std::string& frame,Input input,bool selected,
                    State state,bool affordable,const std::string& badge,float scale)
{
    auto* art=PanelArt::create();
    _pageRoot->addChild(art,1);
    art->setPosition(center);
    art->setScale(scale);
    Color4B text;
    const auto line=V::drawNodeFrame(art,state,affordable,selected,text);
    const Vec2 pos(-3,14);
    art->stamp(panel_art::ICON_BACK,pos,Color4F(.08f,.13f,.11f,1));
    auto* icon=glyph(art,frame,pos,22);
    if(state==State::Locked) icon->setOpacity(140);
    auto* rim=IconView::create();
    art->addChild(rim,3);
    rim->setPosition(pos);
    rim->show(panel_art::ICON_RIM,0,line);
    auto* title=caption(art,name,{0,-32},18,text);
    if(title->getContentSize().width>114) title->setScale(114/title->getContentSize().width);
    if (badge.empty())
    {
        auto* status=IconView::create();
        art->addChild(status,3);
        status->setPosition(V::BADGE_POSITION);
        status->show(V::statusFrame(state==State::Locked ? V::StatusIcon::Lock :
            state==State::Completed ? V::StatusIcon::Check : V::StatusIcon::Up,6),0,line);
    }
    else caption(art,badge,V::BADGE_POSITION,14,badge=="!"?V::WARNING:V::TEXT);
    target(center,{V::NODE_WIDTH*scale,V::NODE_HEIGHT*scale},input);
}
void OathView::link(Vec2 a,Vec2 b,bool active,bool joint)
{
    const Color4F color=active?V::BRASS:Color4F(.43f,.57f,.62f,1);
    _frame->line(a,b,color,3);
    if(joint) _frame->stamp(panel_art::LINK_JOINT,(a+b)*.5f,color);
}
void OathView::open(const Progress& p,const EconomyModel& wallet,int next)
{
    _page=0;
    _branch=p.faith.selected;
    _node=0;
    _part=PartCount;
    _growth=-1;
    _repeat=std::max(1,next-1);
    _repeatMode=_tactics=false;
    _prayer=false;
    show(p,wallet,next);
}
void OathView::show(const Progress& p,const EconomyModel& wallet,int next,const std::string& note,bool summary,bool success)
{
    _availableStage=next;
    if(summary) _page=3;
    if(_repeat<=0 || _repeat>next) _repeat=next;
    close();
    _panel->setVisible(true);
    _frame=PanelArt::create();
    _pageRoot->addChild(_frame);
    _frame->fill({-2000,-2000},{2000,2000},KingdomPanel::shade);
    KingdomPanel::frame(_frame,{-325,-510,650,1020});
    label("守誓钟楼",0,473,32,KingdomPanel::ivory);
    KingdomArt::place(_pageRoot,"close",281,469,3)->setScale(.47f);
    target({281,469},{64,64},{Command::Close});
    int x=-170;
    for(auto amount : {wallet.totalCoins(),wallet.totalCrystals(),p.faith.points})
    {
        glyph(_pageRoot,x<0?V::currencyFrame(Currency::Coins,10):x==0?V::currencyFrame(Currency::Crystals,10):
              std::string(oath_art::FAITH),{float(x-42),431},12);
        auto* balance=caption(_pageRoot,std::to_string(amount),{float(x+14),431},18);
        // 短余额保持原位，十位数余额左侧也要和图标留出间隔。
        balance->setPositionX(x+std::max(14.f,balance->getContentSize().width*.5f-22.f));
        x+=170;
    }
    const char* tabs[]={"守城","机件","神迹与归途","战报"};
    for(int i=0;i<4;++i)
    {
        const float cx=oath::layout::columnX(i);
        bool active=_page==i;
        constexpr GuideTarget keys[] = {GuideTarget::None, GuideTarget::Parts, GuideTarget::Miracles, GuideTarget::Report};
        const Rect tab(cx-75,365,150,43);
        KingdomPanel::tab(_frame,tab,active);
        label(tabs[i],cx,387,20,active ? KingdomPanel::ink : KingdomPanel::pale);
        target({cx,tab.getMidY()},tab.size,{Command::Page,oath::Action::Auto,i});
        if (i) _targets[keys[i]] = tab;
    }
    switch(_page)
    {
    case 0: orders(p,wallet,next); break;
    case 1: machine(p,wallet); break;
    case 2: miracles(p,wallet); break;
    case 3: report(p); break;
    }
    if(!note.empty()) label(note,0,_page==0?-470:-489,17,success ? V::GREEN : V::WARNING);
}
void OathView::close()
{
    _targets.clear();
    _pageRoot->removeAllChildren();
    _details->clearSelection();
    _panel->setVisible(false);
    _monitor=_modal=false;
    _progress=nullptr;
}

void OathView::monitor(const Progress& p,const WatchStatus& s)
{
    if(_modal) return;
    const auto mode = p.journal.catchingUp() ? WatchMode::CatchUp :
                      s.regroup ? WatchMode::Regroup : s.crisis ? WatchMode::Rescue : WatchMode::Battle;
    const bool waiting = mode == WatchMode::Regroup;
    const bool dispatched = p.trip.startMs > 0;
    const bool cargoReady = p.canRecallCargo();
    if(!_monitor || mode != _watchMode || cargoReady != _cargoReady)
    {
        close();
        _monitor=true;
        _watchMode=mode;
        _cargoReady=cargoReady;
        _panel->setVisible(true);
        _frame=PanelArt::create();
        _pageRoot->addChild(_frame);
        _frame->fill({-2000,-2000},{2000,2000},KingdomPanel::shade);
        KingdomPanel::frame(_frame,{-317,-401,634,802});
        label(waiting?"整队搜集":s.crisis?"城墙告急":"钟楼守城",0,338,30,s.crisis?V::WARNING:KingdomPanel::ivory);
        if(waiting)
        {
            KingdomArt::place(_pageRoot,"aura",0,210,1)->setScale(.85f);
            KingdomArt::place(_pageRoot,"cart",0,204,2);
        }
        else WatchIllustration::place(_pageRoot,{0,213},p.machine.tier);
        KingdomPanel::divider(_frame,{0,102},516);
        _progress=caption(_pageRoot,"",{0,-28},22);
        _progress->setAlignment(TextHAlignment::CENTER);
        if(mode!=WatchMode::CatchUp)
        {
            KingdomArt::place(_pageRoot,"close",271,357,3)->setScale(.47f);
            target({271,357},{64,64},{Command::Close});
            const bool history = dispatched && !p.journal.entries().empty();
            const bool lamps = dispatched && p.rules.autonomy && p.faith.canRecallCargo();
            if(history)
                button("离线记录",lamps?-144:0,-200,246,{Command::History},oath_art::CART);
            if(lamps)
                button("万灯归城",history?144:0,-200,258,{Command::RecallCargo},oath_art::LAMP,cargoReady);
            if(!waiting)
                button(s.crisis?"紧急降临":"进入战场",dispatched?-144:0,-308,258,{s.crisis?Command::Rescue:Command::Watch},
                       s.crisis?oath_art::FAITH:IconFrames::progression("weapon_bow"));
            if(dispatched) button("停止并召回",waiting?0:144,-308,258,{Command::Stop},oath_art::CART);
        }
    }
    const auto route = p.trip.order==Order::Repeat?"重守":"推进";
    const char* state=s.crisis?"守军求援，接弓可立即救场":"进入战场，轻触即可降临守城";
    const auto text=!dispatched?
        StringUtils::format("第 %d 关    第 %d 波\n\n城墙 %d%%\n\n自动机守城    ·    本局收益全额结算\n\n%s",
                            s.stage,s.wave,s.wall,state):
        mode==WatchMode::CatchUp?
        StringUtils::format("%s    第 %d 关    ·    胜利 %d 场\n\n在途 %" PRId64 "    入库 %" PRId64 "\n\n正在清点离线战果\n\n剩余 %d 秒",
            route,s.stage,p.report.wins,p.trip.transit,p.report.delivered,s.backlog):
        waiting?
        StringUtils::format("第 %d 关已守住    ·    胜利 %d 场\n\n在途 %" PRId64 "    入库 %" PRId64 "\n\n%d 秒后%s第 %d 关\n\n守军正收拢队伍，清点战利品",
            p.report.stage,p.report.wins,p.trip.transit,p.report.delivered,s.regroup,route,s.stage):
        StringUtils::format("%s    第 %d 关    第 %d 波    %02d:%02d\n\n城墙 %d%%    胜利 %d 场\n\n在途 %" PRId64 "    入库 %" PRId64 "\n\n%s",
            route,s.stage,s.wave,s.elapsed/60,s.elapsed%60,s.wall,p.report.wins,p.trip.transit,p.report.delivered,state);
    if(_progress->getString()!=text) _progress->setString(text);
}
OathView::Input OathView::touch(Vec2 point) const
{
    if(_hud->isVisible())
        for(const auto& c:_controls)
            if(c.root->isVisible() && Rect(-40,-46,80,78).containsPoint(c.root->convertToNodeSpace(point)))
                return {c.action};
    return {Command::None};
}

void OathView::hud(bool playing,const Progress& p,const Battle& b,bool crisis,bool canReturn)
{
    const auto& f=p.faith;
    const bool power=f.hasCombatMiracle() && (!b.miracles.used() || b.miracles.followUp());
    _hud->setVisible(playing && (p.machine.tier || power));
    if(!_hud->isVisible()) return;
    float y=-192;
    auto show=[&](int index,bool visible,const std::string& frame,const char* title)
    {
        auto& c=_controls[index];
        c.root->setVisible(visible);
        if(!visible) return;
        c.root->setPosition(51,y);
        y-=91;
        oath_art::showIcon(c.icon,frame,20);
        if(c.text->getString()!=title) c.text->setString(title);
    };
    show(0,p.machine.tier,b.automatic?oath_art::FAITH:oath_art::part(Ring),
         b.automatic?(crisis?"紧急降临":"降临"):"自动");
    show(2,canReturn,IconFrames::progression("city_wall"),"返回王城");
    if (power)
    {
        const char* names[]={"止息","庇护","裁决"};
        const char* next[]={"贯穿","庇护","齐射"};
        const std::string frames[]={oath_art::BELL,IconFrames::progression("wall_armor"),IconFrames::RESULT_TARGET};
        show(1,true,frames[f.selected],b.miracles.followUp()?next[f.selected]:names[f.selected]);
    }
    else _controls[1].root->setVisible(false);
    const auto status=b.rite.remaining()>0 ? StringUtils::format("%s %.1fs",b.rite.sacrificed()?"献祭":"引导",b.rite.remaining()):"";
    if(_status->getString()!=status) _status->setString(status);
}

GuideSpot OathView::spot(GuideTarget target) const
{
    using T = GuideTarget;
    if (target == T::Auto || target == T::Miracle)
    {
        auto* control = _controls[target == T::Auto ? 0 : 1].root;
        if (!_hud->isVisible() || !control->isVisible()) return {};
        return GuideSpot::local(control, {-40,-46,80,78});
    }
    if (target == T::Orders) return GuideSpot::local(_panel, {-308,-460,616,806});
    if ((target == T::Parts && _page == 1) || (target == T::Miracles && _page == 2) ||
        (target == T::Report && _page == 3) || (target == T::Drive && _part == Ring) ||
        (target == T::Pray && _prayer)) return GuideSpot::done();
    const auto it = _targets.find(target);
    return it == _targets.end() ? GuideSpot{} : GuideSpot::local(_panel, it->second);
}

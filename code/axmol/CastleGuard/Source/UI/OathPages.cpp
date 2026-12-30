#include "UI/OathView.h"
#include "UI/TowerBoard.h"
#include "UI/TowerIcons.h"
#include "UI/OathLayout.h"
#include "UI/IconFrames.h"
#include "UI/IconView.h"
#include "UI/KingdomPanel.h"
#include "UI/UpgradeDetailPanel.h"
#include "UI/OathArt.h"
#include "UI/GrowthLore.h"
#include "UI/WatchIllustration.h"
#include "UI/WatchReview.h"
#include "Progression/GameData.h"
#include <cinttypes>

using namespace ax;
using namespace oath;
namespace V=UpgradeVisuals;
using A=oath::Action;
using C=OathView::Command;
namespace
{
constexpr const char* PARTS[] = {"旋转齿盘","动力机构","制动器","拉弦绞盘","观测镜","追踪机构",
                                 "测距仪","机械计算器","稳定机构","指挥中枢","魔导核心"};
constexpr const char* PURPOSE[] = {"提高转速，驱动绞盘","加快起转","缩短反向制动时间","缩短自动装填间隔",
    "提高测速频率，辅助预瞄","延长目标锁定","延长预瞄距离","提高提前量精度","转向时更快稳定放箭",
    "魔法塔分配目标，优先破盾","缩短凡人施法准备时间"};
constexpr const char* WORLDS[] = {"共生","独立","分支"};
constexpr const char* PATHS[] = {"均衡","机械","神恩"};
constexpr const char* BRANCH[] = {"降临","庇护","神罚","归途"};
constexpr const char* NODES[][4] = {{"钟声止息","凝光","回响","黎明一箭"},{"圣辉屏障","护城","固守","最后的救赎"},
    {"裁决印记","破阵","肃清","天穹齐射"},{"引路灯","护送","封库","万灯归城"}};
constexpr const char* EFFECTS[][4] = {{"敌军放缓","时长加倍","加深减速","再按贯穿前方"},
    {"吸收墙伤","加厚屏障","挡一次重击","危城施放免死一次"},
    {"标记增伤","印记生效时，中箭驱散魔封","击杀传递","再按区域齐射"},
    {"离线城破时减少在途损失","加强护送，进一步减少途损","城仓保全额度翻倍","在派遣战报运回在途金币，守军继续出征"}};

int balance(Token token,const EconomyModel& wallet,const Faith& faith)
{
    if(token==Token::Faith) return faith.points;
    return token==Token::Crystals ? wallet.totalCrystals() : wallet.totalCoins();
}
std::string currency(Token token)
{
    if(token==Token::Faith) return oath_art::FAITH;
    return V::currencyFrame(token==Token::Crystals ? Currency::Crystals : Currency::Coins,11);
}
std::string nodeName(const TowerTree& tree,int i)
{
    const auto& n=tree.nodes[i];
    if(!n.name.empty()) return n.name;
    if(i==TowerTree::Whole) return "整机";
    if(i<TowerTree::Whole) return PARTS[i];
    return NODES[n.branch][(i-TowerTree::Roots)%4];
}
std::string tierName(int tier)
{
    return std::string(watch_review::material(tier))+(tier?"自动机":"");
}
DetailContent promotion(const Machine& m)
{
    DetailContent detail;
    auto upgraded=m;
    detail.title=tierName(m.tier);
    detail.lore=GrowthLore::shared().tier(m.tier);
    detail.complete=!upgraded.promote();
    detail.action=detail.complete?"最高阶":m.tier?"进阶":"装配";
    if(!detail.complete)
    {
        if (!m.tier) detail.description="朝向当前敌人，转向和装填需要时间";
        else if ((!m.levels[Computer] || !m.levels[Range]) && upgraded.levels[Computer] && upgraded.levels[Range])
            detail.description="按箭速和目标移动预瞄";
        else if (!m.levels[Tracker] && upgraded.levels[Tracker]) detail.description="追踪同一目标，减少往返转向";
        else if (!m.levels[oath::Command] && upgraded.levels[oath::Command]) detail.description="与魔法塔协同分配目标";
        else if (!m.levels[Core] && upgraded.levels[Core]) detail.description="装配魔导核心";
        else detail.description="强化全套机件";
        detail.next=StringUtils::format("%s · 上限 %d 级\n机件至少 %d 级",watch_review::material(upgraded.tier),upgraded.cap(),upgraded.floorLevel());
        detail.current=m.tier?StringUtils::format("%s · 上限 %d 级",watch_review::material(m.tier),m.cap()):"神明亲征";
    }
    return detail;
}
}

std::string OathView::feedback(A action, int item)
{
    switch (action)
    {
    case A::Promote: return "整机升级成功";
    case A::Grow:
    case A::Improve: return "升级成功";
    case A::Repair: return "修复完成";
    case A::Offer: return "上供完成";
    case A::Learn: return item/4==Faith::ReturnBranch ? "归途已研习，派遣生效" : "已研习并携带";
    case A::Pray: return "祈福完成";
    default: return "";
    }
}

void OathView::purchase(const Progress& p,const EconomyModel& wallet,DetailContent detail,A action,int item)
{
    const auto fee=p.quote(action,item,_availableStage);
    const int index=action==A::Promote ? TowerTree::Whole :
        action==A::Learn ? TowerTree::Roots+item :
        action==A::Offer ? TowerTree::miracle(item,0) :
        action==A::Grow || action==A::Improve ? item : -1;
    if(index>=0)
    {
        const auto& tree=p.rules.tree;
        const auto& n=tree.nodes[index];
        if(!n.name.empty()) detail.title=n.name;
        if(!n.description.empty() && action==A::Promote) detail.description=n.description;
        if(!detail.complete && n.unlockStage>_availableStage)
            detail.addRequirement(false,StringUtils::format("第 %d 关开放",n.unlockStage));
        if(!detail.complete && !p.meetsRequirements(index,_availableStage))
        {
            if(index>=TowerTree::Builtins && n.branch<0 && !p.machine.tier)
                detail.addRequirement(false,"先装配整机");
            if(n.branch==3 && !p.rules.autonomy && action==A::Grow) detail.addRequirement(false,"归途需要自主作战");
            bool met=n.prerequisites.empty() || !n.any;
            for(auto r:n.prerequisites)
                if((p.nodeLevel(r.index)>=r.level)==n.any) { met=n.any; break; }
            if(!met)
            {
                std::string required;
                for(auto r:n.prerequisites)
                    if(p.nodeLevel(r.index)<r.level)
                    {
                        if(!required.empty()) required+=n.any?" 或 ":"、";
                        required+=nodeName(tree,r.index);
                        if(r.level>1) required+=" "+std::to_string(r.level)+"级";
                    }
                detail.addRequirement(false,"需要 "+required);
            }
        }
        if(!detail.requirements.empty() && !n.lockedDescription.empty()) detail.description=n.lockedDescription;
    }
    detail.ready=!detail.complete && fee.amount>=0 && detail.requirements.empty();
    detail.cost=std::max(0,fee.amount);
    if(detail.ready && !detail.cost && action==A::Promote) detail.action="免费"+detail.action;
    _details->present(detail,balance(fee.currency,wallet,p.faith),currency(fee.currency),
        [this,action,item] { activate({C::Edit,action,item}); });
}
void OathView::orders(const Progress& p,const EconomyModel& wallet,int next)
{
    const auto& m=p.machine;
    const auto& o=p.orders;
    const auto& r=p.rules;
    if(!m.tier)
    {
        WatchIllustration::place(_pageRoot,{0,239},1);
        KingdomPanel::divider(_frame,{0,142},510);
        label("神明离席时，钟楼接守圣弓",0,115,24);
        for(int i=0;i<3;++i)
        {
            const char* names[]={"驱动","追踪","预瞄"};
            const int parts[]={Ring,Tracker,Computer};
            const float x=(i-1)*182.f;
            card({x,-30},names[i],tower_icons::frame(p.rules.tree,parts[i]),{C::Page,A::Auto,1},false,
                 i?State::Locked:State::Available,true);
            label(watch_review::material(i==2 ? std::max(m.requiredTier(Computer),m.requiredTier(Range)) : m.requiredTier(parts[i])),x,-119,19,V::MUTED);
            if(i) link({x-182,-30},{x,-30},false);
        }
        auto detail=promotion(m);
        detail.title="木制自动机";
        purchase(p,wallet,detail,A::Promote,0);
        return;
    }
    const auto& data=GameData::getInstance();
    WatchIllustration::place(_pageRoot,{0,255},m.tier);
    label(tierName(m.tier),0,141,25,KingdomPanel::gold);
    KingdomPanel::divider(_frame,{0,110},560);
    const bool magic=r.casting && m.tier>=std::max(m.requiredTier(Core),m.requiredTier(oath::Command));
    button(o.autoBow?"自动机执弓":"神明执弓",-150,56,282,{C::Edit,A::Auto},
           o.autoBow?oath_art::part(Ring):oath_art::FAITH);
    button(std::string("优先 · ")+watch_review::priority(o.priority),150,56,282,
           {C::Edit,A::Priority},IconFrames::RESULT_TARGET);
    if(magic)
        button(_tactics?"收起施法指令":"施法指令",0,-20,270,{C::Tactics},IconFrames::progression("magic_tower"));
    if(magic && _tactics)
    {
        button(o.cast?"自动施法 · 开":"自动施法 · 关",-150,-132,280,{C::Edit,A::Casting},oath_art::part(Core));
        button(StringUtils::format("留蓝 %d%%",o.reserve),150,-132,280,{C::Edit,A::Reserve},IconFrames::CHOICE_MANA_CHARM,o.cast);
        const bool sacrifice=r.ritual==Ritual::Sacrifice || (r.ritual==Ritual::Either && o.sacrifice);
        const char* ritual=sacrifice?"献祭 · 击杀蓄能":"引导 · 占用一座塔";
        if(r.ritual==Ritual::Either) button(ritual,0,-237,350,{C::Edit,A::Sacrifice},oath_art::LAMP,o.cast);
        else label(ritual,0,-237,20,V::MUTED);
        return;
    }
    if(!r.autonomy)
    {
        label("触碰战场，随时取回圣弓",0,-151,21,V::MUTED);
        button("查看机件",0,-266,265,{C::Page,A::Auto,1},oath_art::part(Ring));
        return;
    }
    const int stage=_repeatMode?_repeat:next;
    const auto reason=data.attendanceAt(stage);
    const bool blocked=reason!=Attendance::Free;
    KingdomPanel::inset(_frame,{-292,-339,584,magic?265.f:320.f});
    for(int i=0;i<2;++i)
    {
        const bool active=_repeatMode==bool(i);
        const Rect tab(i?5:-269,magic?-142:-102,264,50);
        KingdomPanel::tab(_frame,tab,active);
        label(i?"重守一关":"连续推进",tab.getMidX(),tab.getMidY(),21,active?KingdomPanel::ink:KingdomPanel::pale);
        target({tab.getMidX(),tab.getMidY()},tab.size,{C::Route,A::Auto,i});
    }
    const float y=magic?-191:-165;
    if(_repeatMode)
    {
        button("上一关",-184,y,133,{C::Stage,A::Auto,_repeat-1},"",_repeat>1);
        button("下一关",184,y,133,{C::Stage,A::Auto,_repeat+1},"",_repeat<next);
    }
    label(StringUtils::format(_repeatMode?"第 %d 关":"从第 %d 关出发",stage),0,y,24);
    const char* gate=reason==Attendance::Boss?"首领来袭，需要神明亲临":
                     reason==Attendance::Story?"关键剧情，需要神明亲临":"新手教学，需要神明亲临";
    label(blocked?gate:StringUtils::format("在线全额   ·   离线首通 %d%%，其余 %d%%",
          r.advancePercent,r.repeatPercent),0,-254,19,
          blocked?KingdomPanel::gold:KingdomPanel::pale);
    label(blocked?"亲临战场守到胜利，可全程由自动机执弓":
          StringUtils::format("每胜整队 %d 秒  ·  离线每 %d 胜运回  ·  %d 分钟后坚守",
                              r.regroupSeconds,r.deliveryInterval,p.offlineMinutes()),0,-301,17,V::MUTED);
    if(blocked)
        button(stage==next?"响应求援":"此关须亲征",0,-407,384,{C::Summon},oath_art::BELL,stage==next);
    else if(!_repeatMode && !data.hasUnclearedStages())
        button("已全部通关",0,-407,384,{C::Advance},"",false);
    else
        button(_repeatMode?"派遣重守":"派遣守军",0,-407,384,{_repeatMode?C::Repeat:C::Advance,A::Auto,_repeatMode?_repeat:0},oath_art::CART);
}

void OathView::machine(const Progress& p,const EconomyModel& wallet)
{
    const auto& m=p.machine;
    const auto& tree=p.rules.tree;
    const TowerBoard board(tree,-1);
    drawBoard(board,p,wallet);
    // A label describes installation, never an extra purchase or a prerequisite.
    std::vector<int> tiers(board.rows,0);
    for(int i=0;i<=PartCount;++i)
    {
        const bool whole=i==PartCount;
        const bool damage=!whole && m.damage[i];
        const bool locked=(!whole && !m.levels[i]) || (!damage && !p.meetsRequirements(i,_availableStage));
        const auto fee=p.quote(whole?A::Promote:damage?A::Repair:A::Improve,i,_availableStage);
        const auto pos=board.centres[i];
        const auto badge=whole?std::to_string(m.tier):!m.levels[i]?"":m.efficiency(i)<100?"!":std::to_string(m.levels[i]);
        card({pos.x,pos.y},nodeName(tree,i),tower_icons::frame(tree,i),
             {C::Part,A::Auto,i},_growth<0 && i==_part,locked?State::Locked:fee.amount<0?State::Completed:State::Available,
             !locked && !damage && fee.amount>=0 && fee.amount<=balance(fee.currency,wallet,p.faith),badge,board.scale);
        if(whole) continue;
        auto& tier=tiers[tree.nodes[i].row];
        const int required=m.requiredTier(i);
        tier=tier && tier!=required ? -1 : required;
    }
    for(int row=0;row<board.rows;++row)
        if(tiers[row]>0 && (!row || tiers[row]!=tiers[row-1]))
            label(watch_review::material(tiers[row]),(oath::layout::machineMargin-oath::layout::width)/2.f,
                  oath::layout::rowY(false,board.rows,row),18,tiers[row]<=m.tier?KingdomPanel::gold:V::MUTED);
    if(_growth>=0) return growthDetail(p,wallet);
    if(_part==PartCount) return purchase(p,wallet,promotion(m),A::Promote,0);
    const int i=_part;
    DetailContent detail;
    detail.title=nodeName(p.rules.tree,i);
    detail.lore=GrowthLore::shared().part(i);
    detail.description=p.rules.tree.nodes[i].description.empty()?PURPOSE[i]:p.rules.tree.nodes[i].description;
    detail.current=StringUtils::format("%d / %d 级 · 效率 %d%%",m.levels[i],m.cap(),m.efficiency(i));
    const int source=Machine::supplyPart(i);
    if(!m.levels[i])
    {
        detail.current.clear();
        detail.action="未装配";
        detail.addRequirement(false,tierName(m.requiredTier(i))+"解锁");
    }
    else if(m.damage[i] || (source>=0 && m.damage[source]))
    {
        const int fix=m.damage[i]?i:source;
        auto repaired=m;
        repaired.damage[fix]=0;
        detail.next=StringUtils::format("效率 %d%%",repaired.efficiency(i));
        detail.action=std::string("修复")+nodeName(p.rules.tree,fix);
        detail.description+=std::string(" · ")+nodeName(p.rules.tree,fix)+"受损";
        purchase(p,wallet,detail,A::Repair,fix);
        return;
    }
    else
    {
        detail.complete=m.levels[i]>=m.cap();
        detail.action=detail.complete?"等级已满":"升级";
        if(!detail.complete) detail.next=StringUtils::format("%d 级",m.levels[i]+1);
    }
    purchase(p,wallet,detail,A::Improve,i);
}

void OathView::miracles(const Progress& p,const EconomyModel& wallet)
{
    const auto& f=p.faith;
    const int b=_branch;
    const bool offered=f.offered & (1<<b);
    const bool passive=b==Faith::ReturnBranch;
    const bool disabled=passive && !p.rules.autonomy;
    const TowerBoard board(p.rules.tree,b);
    drawBoard(board,p,wallet);
    for(int i:board.cards)
    {
        if(i>=TowerTree::Builtins) continue;
        const auto& config=p.rules.tree.nodes[i];
        const int branch=config.branch,n=(i-TowerTree::Roots)%4;
        const auto fee=!n && !(f.offered & (1<<branch)) ? p.quote(A::Offer,branch,_availableStage) :
            p.quote(A::Learn,branch*4+n,_availableStage);
        const bool known=f.learned(branch,n);
        const auto pos=board.centres[i];
        const char* badge = n || !known ? "" : branch==Faith::ReturnBranch ? "常" :
                            f.selected==branch ? "携" : "";
        card({pos.x,pos.y},n || !config.name.empty() ? nodeName(p.rules.tree,i) : BRANCH[branch],
             tower_icons::frame(p.rules.tree,i),{n?C::Miracle:C::Branch,A::Auto,n?n:branch},
             branch==b && (n==0 || (_growth<0 && !_prayer && _node==n)),
             known?State::Completed:fee.amount<0?State::Locked:State::Available,
             fee.amount<=balance(fee.currency,wallet,f),badge);
    }
    button(StringUtils::format("祈福 × %d",f.prayers),-176,oath::layout::prayerY,238,{C::Prayer},oath_art::LAMP);
    if(p.rules.world==World::Branch)
        button(std::string("路线 · ")+PATHS[int(f.path)],176,oath::layout::prayerY,238,{C::Edit,A::ChangePath},oath_art::FAITH);
    else label(std::string(WORLDS[int(p.rules.world)])+" · 信仰",176,oath::layout::prayerY,19,V::MUTED);
    if(_growth>=0) return growthDetail(p,wallet);
    DetailContent detail;
    if(_prayer)
    {
        detail.title="祈福";
        detail.lore=GrowthLore::shared().prayer();
        detail.description="守城胜利可积累祈福次数";
        detail.current=StringUtils::format("信仰 %d",f.points);
        detail.next=StringUtils::format("信仰 +%d",p.rules.costs.prayerGain);
        detail.action=f.prayers?"祈福":"暂无次数";
        if(!f.prayers) detail.addRequirement(false,"等待下一次守城胜利");
        purchase(p,wallet,detail,A::Pray,0);
        return;
    }
    const int selected=TowerTree::miracle(b,_node);
    const auto& config=p.rules.tree.nodes[selected];
    detail.title=nodeName(p.rules.tree,selected);
    detail.lore=GrowthLore::shared().miracle(b,_node);
    detail.description=config.description.empty()?EFFECTS[b][_node]:config.description;
    if(passive && p.rules.returnNodeMinutes)
        detail.description+=StringUtils::format(" · 离线 +%d 分钟",p.rules.returnNodeMinutes);
    if(disabled || !offered)
    {
        detail.action=disabled?"未开放":"上供";
        detail.current=std::string(BRANCH[b])+" · 未供奉";
        detail.next="开放研习";
        if(disabled) detail.addRequirement(false,"归途需要自主作战");
        purchase(p,wallet,detail,A::Offer,b);
    }
    else if(passive && f.learned(b,_node))
    {
        detail.complete=true;
        detail.action="常驻生效";
        detail.current=StringUtils::format("派遣 · 离线上限 %d 分钟",p.offlineMinutes());
        _details->present(detail,0,"",{});
    }
    else if(f.learned(b,_node))
    {
        detail.complete=f.selected==b;
        detail.action=detail.complete?"已携带":"携带";
        detail.current=std::string(BRANCH[b])+" · 每战一次";
        purchase(p,wallet,detail,A::Select,b);
    }
    else
    {
        detail.action="研习";
        if(p.meetsRequirements(selected,_availableStage))
        {
            detail.current=passive ? "派遣 · 未研习" : "未研习";
            detail.next=passive ? "研习后常驻" : "习得并携带";
        }
        purchase(p,wallet,detail,A::Learn,b*4+_node);
    }
}

void OathView::report(const Progress& p)
{
    const auto& a=p.report;
    const auto& battles=p.history.entries();
    const bool offline=!p.journal.entries().empty();
    if(!battles.empty())
        button("战斗回顾",offline?-148:0,-342,276,{C::Review},IconFrames::RESULT_TARGET);
    if(offline)
        button("离线记录",battles.empty()?0:148,-342,276,{C::History},oath_art::CART);
    if(!a.stage && a.stop==Stop::None)
    {
        if(battles.empty())
        {
            auto* cart=IconView::create();
            cart->show(oath_art::CART,60);
            _pageRoot->addChild(cart);
            cart->setPosition(0,105);
            label("暂无守城战报",0,-15,23,V::MUTED);
        }
        else
        {
            const auto& last=battles.front();
            KingdomPanel::crest(_frame,{0,173},1.3f);
            label(StringUtils::format("第 %d 关 · %s",last.stage,last.victory?"守城成功":"城墙失守"),0,55,30);
            label(watch_review::summary(last),0,0,22,KingdomPanel::gold);
            label("委托守军后，可在这里查看出征收支",0,-69,20,V::MUTED);
        }
        button("前往守城",0,-160,256,{C::Page});
        return;
    }
    std::string title;
    if(a.stage) title=StringUtils::format("守军战报 · 第 %d 关",a.stage);
    if(a.stage && a.wave) title+=StringUtils::format("第 %d 波",a.wave);
    label(title+"   "+oathStopText(a.stop),0,286,25);
    auto stat=[&](int ix,const std::string& frame,const std::string& name,const std::string& value) {
        const float x=(ix%3-1)*194.f, y=169.f-(ix/3)*142;
        auto* icon=IconView::create();
        icon->setPosition(x,y);
        oath_art::showIcon(icon,frame,22);
        _pageRoot->addChild(icon);
        label(name,x,y-47,17,V::MUTED);
        label(value,x,y-80,22);
    };
    stat(0,oath_art::part(oath::Command),"胜利",std::to_string(a.wins));
    stat(1,IconFrames::progression("city_wall"),"城墙",std::to_string(a.wall)+"%");
    stat(2,IconFrames::RESULT_TARGET,"自动机命中",StringUtils::format("%d / %d",a.hits,a.shots));
    stat(3,IconFrames::CHOICE_SUPPLIES,"搜集损耗",std::to_string(-a.costs));
    stat(4,IconFrames::CHOICE_COINS,"搜集所得",std::to_string(a.gathered));
    stat(5,oath_art::CART,"运回",std::to_string(a.delivered));
    stat(6,IconFrames::progression("burn"),"途损",std::to_string(-a.lost));
    stat(7,IconFrames::progression("fatal_blow"),"洗劫",std::to_string(-a.raided));
    stat(8,oath_art::FAITH,"信仰","+"+std::to_string(a.faith));
    label(StringUtils::format("入库净额  %+" PRId64 " 金币",a.netCoins()),0,-260,24,
          a.netCoins()<0?V::WARNING:a.netCoins()>0?V::GREEN:KingdomPanel::pale);
    for(int i=0;i<PartCount;++i)
        if(p.machine.damage[i])
        {
            button(std::string("检修 · ")+PARTS[i],0,-423,314,{C::Page,A::Repair,1},tower_icons::frame(p.rules.tree,i));
            _part=i;
            return;
        }
    button("返回王城",0,-423,288,{C::Close});
}

void OathView::drawBoard(const TowerBoard& board,const Progress& p,const EconomyModel& wallet)
{
    for(const auto& wire:board.wires)
    {
        const auto& requirements=p.rules.tree.nodes[wire.to].prerequisites;
        const bool active=wire.supply ? p.machine.levels[wire.to] && p.machine.functional(wire.from) :
            std::any_of(requirements.begin(),requirements.end(),[&](auto r){
                return r.index==wire.from && p.nodeLevel(r.index)>=r.level;
            });
        for(size_t j=1;j<wire.points.size();++j)
        {
            const auto a=wire.points[j-1],b=wire.points[j];
            link({a.x,a.y},{b.x,b.y},active,j+1==wire.points.size());
        }
    }
    for(int i:board.cards)
    {
        if(i<TowerTree::Builtins) continue;
        const auto& n=p.rules.tree.nodes[i];
        const auto fee=p.quote(A::Grow,i,_availableStage);
        const auto pos=board.centres[i];
        const int level=p.nodeLevel(i);
        const bool locked=!p.meetsRequirements(i,_availableStage);
        card({pos.x,pos.y},n.name,tower_icons::frame(p.rules.tree,i),{C::Growth,A::Auto,i},i==_growth,
             locked?State::Locked:fee.amount<0?State::Completed:State::Available,
             fee.amount<=balance(fee.currency,wallet,p.faith),level?std::to_string(level):"",board.scale);
    }
}

void OathView::growthDetail(const Progress& p,const EconomyModel& wallet)
{
    const auto& n=p.rules.tree.nodes[_growth];
    const int level=p.nodeLevel(_growth);
    DetailContent detail;
    detail.title=n.name;
    detail.description=n.description;
    detail.lore=n.lore;
    detail.complete=level>=p.rules.tree.cap(_growth);
    detail.action=detail.complete?"等级已满":level?"升级":"研习";
    auto value=[&](int rank){
        std::string line=std::to_string(rank)+" 级";
        for(const auto& effect:n.effects)
        {
            std::string label;
#define OATH_ROW(...)
#define OATH_INT(key,lo,hi,base,section,title) if(effect.attribute==#key) label=title;
#define OATH_FLOAT OATH_INT
#include "Oath/MachineTuning.def"
#include "Oath/OathTuning.def"
#undef OATH_INT
#undef OATH_FLOAT
#undef OATH_ROW
            const char* format=effect.operation=="multiply"?" ×%.4g":effect.operation=="set"?" =%.4g":" %+.4g";
            line+="\n"+label+(rank?StringUtils::format(format,effect.at(rank)):" · 未生效");
        }
        return line;
    };
    detail.current=value(level);
    if(!detail.complete) detail.next=value(level+1);
    purchase(p,wallet,detail,A::Grow,_growth);
}

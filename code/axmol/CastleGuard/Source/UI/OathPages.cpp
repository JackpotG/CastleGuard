#include "UI/OathView.h"
#include "UI/IconFrames.h"
#include "UI/IconView.h"
#include "UI/KingdomPanel.h"
#include "UI/UpgradeDetailPanel.h"
#include "UI/OathArt.h"
#include "UI/GrowthLore.h"

using namespace ax;
using namespace oath;
namespace V=UpgradeVisuals;
using A=oath::Action;
using C=OathView::Command;
namespace
{
constexpr const char* TIERS[] = {"未装配", "木制", "青铜", "精钢", "精密", "魔导", "圣铸"};
constexpr const char* PARTS[] = {"旋转齿盘","动力机构","制动器","拉弦绞盘","观测镜","追踪机构",
                                 "测距仪","机械计算器","稳定机构","指挥中枢","魔导核心"};
constexpr const char* PURPOSE[] = {"提高转速，驱动绞盘","加快起转","缩短反向制动时间","缩短自动装填间隔",
    "提高测速频率，辅助预瞄","延长目标锁定","延长预瞄距离","提高提前量精度","转向时更快稳定放箭",
    "魔法塔分配目标，优先破盾","缩短凡人施法准备时间"};
constexpr const char* PRIORITIES[] = {"临墙","高速","远程","治疗","残血","爆破","避盾","密集"};
constexpr const char* WORLDS[] = {"共生","独立","分支"};
constexpr const char* PATHS[] = {"均衡","机械","神恩"};
constexpr const char* BRANCH[] = {"降临","庇护","神罚","归途"};
constexpr const char* NODES[][4] = {{"钟声止息","凝光","回响","黎明一箭"},{"圣辉屏障","护城","固守","最后的救赎"},
    {"裁决印记","破阵","肃清","天穹齐射"},{"引路灯","护送","封库","万灯归城"}};
constexpr const char* EFFECTS[][4] = {{"敌军放缓","时长加倍","加深减速","再按贯穿前方"},
    {"吸收墙伤","加厚屏障","挡一次重击","危城施放免死一次"},
    {"标记增伤","印记生效时，中箭驱散魔封","击杀传递","再按区域齐射"},
    {"降低途损","强化护送","加倍保全","再按召回并停收"}};
constexpr const char* STOPS[] = {"本场记录","首领前休整","已全部通关","城破停机","主动召回","权限关闭","待领首通奖励","关卡已变更"};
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
std::string symbol(int branch,int node)
{
    static const std::string icons[][4]={
        {oath_art::BELL,IconFrames::progression("mana_flow"),IconFrames::progression("frost_nova"),IconFrames::progression("power_shot")},
        {IconFrames::progression("wall_armor"),IconFrames::progression("city_wall"),IconFrames::progression("thorn_armor"),oath_art::FAITH},
        {IconFrames::RESULT_TARGET,IconFrames::progression("fatal_blow"),IconFrames::progression("lightning_strike"),IconFrames::progression("arrow_rain")},
        {oath_art::LAMP,oath_art::CART,IconFrames::CHOICE_SUPPLIES,IconFrames::CHOICE_COINS}};
    return icons[branch][node];
}
std::string tierName(int tier)
{
    return std::string(TIERS[tier])+(tier?"自动机":"");
}
DetailContent promotion(const Machine& m)
{
    DetailContent detail;
    constexpr const char* next[]={"朝向当前敌人，转向和装填需要时间","追踪同一目标，减少往返转向",
        "按箭速和目标移动预瞄","与魔法塔协同分配目标","装配魔导核心","强化全套机件"};
    auto upgraded=m;
    detail.title=tierName(m.tier);
    detail.lore=GrowthLore::shared().tier(m.tier);
    detail.complete=!upgraded.promote();
    detail.action=detail.complete?"最高阶":m.tier?"进阶":"装配";
    if(!detail.complete)
    {
        detail.description=next[m.tier];
        detail.next=StringUtils::format("%s · 上限 %d 级\n机件至少 %d 级",TIERS[upgraded.tier],upgraded.cap(),upgraded.floorLevel());
        detail.current=m.tier?StringUtils::format("%s · 上限 %d 级",TIERS[m.tier],m.cap()):"神明亲征";
    }
    return detail;
}
}

std::string OathView::feedback(A action)
{
    switch (action)
    {
    case A::Promote: return "整机升级成功";
    case A::Improve: return "升级成功";
    case A::Repair: return "修复完成";
    case A::Offer: return "上供完成";
    case A::Learn: return "已研习并携带";
    case A::Pray: return "祈福完成";
    default: return "";
    }
}

void OathView::purchase(const Progress& p,const EconomyModel& wallet,DetailContent detail,A action,int item)
{
    const auto fee=p.quote(action,item);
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
        auto* bell=IconView::create();
        _pageRoot->addChild(bell);
        bell->show(oath_art::BELL,65);
        bell->setPosition(0,229);
        label("神明离席时，钟楼接守圣弓",0,115,24);
        for(int i=0;i<3;++i)
        {
            const char* names[]={"驱动","追踪","预瞄"};
            const int parts[]={Ring,Tracker,Computer};
            const float x=(i-1)*182.f;
            card({x,-30},names[i],oath_art::part(parts[i]),{C::Page,A::Auto,1},false,
                 i?State::Locked:State::Available,true);
            label(TIERS[i+1],x,-119,19,V::MUTED);
            if(i) link({x-182,-30},{x,-30},false);
        }
        auto detail=promotion(m);
        detail.title="木制自动机";
        purchase(p,wallet,detail,A::Promote,0);
        return;
    }
    label(tierName(m.tier),0,312,24);
    button(o.autoBow?"开场自动":"开场亲征",-154,238,288,{C::Edit,A::Auto},o.autoBow?oath_art::part(Ring):oath_art::FAITH);
    button(std::string("优先 · ")+PRIORITIES[int(o.priority)],154,238,288,{C::Edit,A::Priority},IconFrames::RESULT_TARGET);
    if(r.casting)
    {
        const bool unlocked=m.tier>=Machine::requiredTier(Core);
        const bool sacrifice=r.ritual==Ritual::Sacrifice || (r.ritual==Ritual::Either && o.sacrifice);
        button(o.cast?"凡人施法 · 开":"凡人施法 · 关",-154,147,288,{C::Edit,A::Casting},IconFrames::progression("magic_tower"),unlocked);
        button(StringUtils::format("留蓝 %d%%",o.reserve),154,147,288,{C::Edit,A::Reserve},IconFrames::CHOICE_MANA_CHARM,unlocked);
        const char* ritual=sacrifice?"献祭 · 击杀蓄能":"引导 · 占用一座塔";
        if(!unlocked) label("魔导级解锁凡人施法",0,66,19,V::MUTED);
        else if(r.ritual==Ritual::Either) button(ritual,0,66,350,{C::Edit,A::Sacrifice},oath_art::LAMP);
        else label(ritual,0,66,20,V::MUTED);
    }
    if(!r.autonomy)
    {
        label("进入战场后，轻触「自动」交由钟楼操弓",0,-137,21,V::MUTED);
        button("查看机件",0,-266,265,{C::Page,A::Auto,1},oath_art::part(Ring));
        return;
    }
    KingdomPanel::divider(_frame,{0,0},574);
    label("自主作战",0,-43,24);
    button(o.attackBoss?"首领 · 继续":"首领 · 坚守",-154,-114,288,{C::Edit,A::Boss},IconFrames::progression("fatal_blow"));
    button(o.hold?"坚守 · 重守":"坚守 · 休整",154,-114,288,{C::Edit,A::Hold},IconFrames::progression("city_wall"));
    button("上一关",-210,-199,152,{C::Stage,A::Auto,_repeat-1},"",_repeat>1);
    label(StringUtils::format("重守第 %d 关",_repeat),0,-199,20);
    button("下一关",210,-199,152,{C::Stage,A::Auto,_repeat+1},"",_repeat<next);
    label(StringUtils::format("每 %d 胜运回 · 离线 %d 分钟 · 城破损失货物和机件",r.deliveryInterval,r.offlineMinutes),0,-286,18,V::WARNING);
    button(StringUtils::format("连续推进  %d%%",r.advancePercent),-154,-393,288,{C::Advance},oath_art::part(oath::Command));
    button(StringUtils::format("反复守关  %d%%",r.repeatPercent),154,-393,288,{C::Repeat,A::Auto,_repeat},oath_art::CART);
}
void OathView::machine(const Progress& p,const EconomyModel& wallet)
{
    const auto& m=p.machine;
    const int placement[]={PartCount,Ring,Brake,Motor,Tracker,Winch,Stabilizer,Range,Core,Computer,Lens,oath::Command};
    std::array<Vec2,PartCount+1> positions;
    for(int j=0;j<=PartCount;++j) positions[placement[j]]={(j%4-1.5f)*149,242.f-(j/4)*178};
    for(int i=0;i<=PartCount;++i)
    {
        const bool whole=i==PartCount;
        const bool installed=whole || m.levels[i]>0;
        const bool damage=!whole && m.damage[i];
        const int supply=Machine::supplyPart(i);
        if(supply>=0) link(positions[supply],positions[i],installed && m.functional(supply));
        const auto fee=p.quote(whole?A::Promote:damage?A::Repair:A::Improve,i);
        const std::string badge=whole?std::to_string(m.tier):!installed?"":m.efficiency(i)<100?"!":std::to_string(m.levels[i]);
        card(positions[i],whole?"整机":PARTS[i],whole?oath_art::BELL:oath_art::part(i),{C::Part,A::Auto,i},i==_part,
             !installed?State::Locked:fee.amount<0?State::Completed:State::Available,
             !damage && fee.amount<=balance(fee.currency,wallet,p.faith),badge);
    }
    if(_part==PartCount)
    {
        purchase(p,wallet,promotion(m),A::Promote,0);
        return;
    }
    const int i=_part;
    DetailContent detail;
    detail.title=PARTS[i];
    detail.lore=GrowthLore::shared().part(i);
    detail.description=PURPOSE[i];
    detail.current=StringUtils::format("%d / %d 级 · 效率 %d%%",m.levels[i],m.cap(),m.efficiency(i));
    const int source=Machine::supplyPart(i);
    if(!m.levels[i])
    {
        detail.current.clear();
        detail.action="未装配";
        detail.addRequirement(false,tierName(Machine::requiredTier(i))+"解锁");
    }
    else if(m.damage[i] || (source>=0 && m.damage[source]))
    {
        const int fix=m.damage[i]?i:source;
        auto repaired=m;
        repaired.damage[fix]=0;
        detail.next=StringUtils::format("效率 %d%%",repaired.efficiency(i));
        detail.action=std::string("修复")+PARTS[fix];
        detail.description+=std::string(" · ")+PARTS[fix]+"受损";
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
    const bool disabled=b==3 && !p.rules.autonomy;
    const Vec2 pos[]={{(b-1.5f)*148,274},{-122,98},{122,98},{0,-63}};
    auto node=[&](int branch,int n,Vec2 center) {
        const auto fee=!n && !(f.offered & (1<<branch)) ? p.quote(A::Offer,branch) : p.quote(A::Learn,branch*4+n);
        const bool known=f.learned(branch,n);
        card(center,n?NODES[branch][n]:BRANCH[branch],symbol(branch,n),
             {n?C::Miracle:C::Branch,A::Auto,n?n:branch},branch==b && (n==0 || (!_prayer && _node==n)),
             known?State::Completed:fee.amount<0?State::Locked:State::Available,
             fee.amount<=balance(fee.currency,wallet,f),!n && known && f.selected==branch?"携":"");
    };
    for(int i=0;i<4;++i) node(i,0,{(i-1.5f)*148,274});
    for(int n : {1,2})
    {
        // Route both branches through the gap below the row of roots.
        const Vec2 junction(pos[0].x,185);
        link(pos[0],junction,f.learned(b,0));
        link(junction,{pos[n].x,185},f.learned(b,0));
        link({pos[n].x,185},pos[n],f.learned(b,0));
        link(pos[n],pos[3],f.learned(b,n));
    }
    for(int n=1;n<=3;++n) node(b,n,pos[n]);
    button(StringUtils::format("祈福 × %d",f.prayers),-176,-192,238,{C::Prayer},oath_art::LAMP);
    if(p.rules.world==World::Branch)
        button(std::string("路线 · ")+PATHS[int(f.path)],176,-192,238,{C::Edit,A::ChangePath},oath_art::FAITH);
    else label(std::string(WORLDS[int(p.rules.world)])+" · 信仰",176,-192,19,V::MUTED);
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
    detail.title=NODES[b][_node];
    detail.lore=GrowthLore::shared().miracle(b,_node);
    detail.description=EFFECTS[b][_node];
    if(disabled || !offered)
    {
        detail.action=disabled?"未开放":"上供";
        detail.current=std::string(BRANCH[b])+" · 未供奉";
        detail.next="开放研习";
        if(disabled) detail.addRequirement(false,"归途需要自主作战");
        purchase(p,wallet,detail,A::Offer,b);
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
        if(_node && !f.learned(b,0)) detail.addRequirement(false,std::string("先研习")+NODES[b][0]);
        else if(_node==3 && !(f.tree[b]&6)) detail.addRequirement(false,"先研习任一分支");
        else { detail.current="未研习"; detail.next="习得并携带"; }
        purchase(p,wallet,detail,A::Learn,b*4+_node);
    }
}

void OathView::report(const Progress& p)
{
    const auto& a=p.report;
    if(!a.stage && a.stop==Stop::None)
    {
        auto* cart=IconView::create();
        cart->show(oath_art::CART,60);
        _pageRoot->addChild(cart);
        cart->setPosition(0,105);
        label("暂无守城战报",0,-15,23,V::MUTED);
        button("前往守城",0,-160,256,{C::Page});
        return;
    }
    label(StringUtils::format("第 %d 关 · 第 %d 波    %s",a.stage,a.wave,STOPS[int(a.stop)]),0,286,25);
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
    stat(2,IconFrames::RESULT_TARGET,"命中",StringUtils::format("%d / %d",a.hits,a.shots));
    stat(3,IconFrames::CHOICE_SUPPLIES,"搜集费",std::to_string(-a.costs));
    stat(4,IconFrames::CHOICE_COINS,"实收",std::to_string(a.gathered));
    stat(5,oath_art::CART,"运回",std::to_string(a.delivered));
    stat(6,IconFrames::progression("burn"),"途损",std::to_string(-a.lost));
    stat(7,IconFrames::progression("fatal_blow"),"洗劫",std::to_string(-a.raided));
    stat(8,oath_art::FAITH,"信仰","+"+std::to_string(a.faith));
    label(StringUtils::format("入库净额  %+d 金币",a.delivered-a.raided),0,-287,26,V::GREEN);
    for(int i=0;i<PartCount;++i)
        if(p.machine.damage[i])
        {
            button(std::string("检修 · ")+PARTS[i],0,-401,314,{C::Page,A::Repair,1},oath_art::part(i));
            _part=i;
            return;
        }
    button("返回王城",0,-401,288,{C::Close});
}

#include "UI/OathView.h"
#include "UI/KingdomArt.h"
#include "UI/KingdomPanel.h"
#include "UI/MonsterView.h"
#include "UI/OathArt.h"
#include "UI/IconView.h"
#include "UI/IconFrames.h"
#include "Battle/MonsterCatalog.h"
#include <ctime>
#include <cinttypes>

using namespace ax;
using namespace oath;
namespace V = UpgradeVisuals;

// 万灯归城只回应这次已完成的交付。切页会移除整组灯光，账本不依赖动画。
void OathView::cargoDelivered(int amount)
{
    if (!_monitor || _modal || amount < 0) return;
    auto* note = KingdomArt::label(_pageRoot, StringUtils::format("本次入库 +%d 金币", amount),
                                   0, -254, 20, KingdomPanel::gold, 3);
    note->runAction(Sequence::create(DelayTime::create(1.65f), FadeOut::create(.24f),
                                     RemoveSelf::create(), nullptr));
    if (!amount) return;
    for (float side : {-1.f, 1.f})
        for (int i = 0; i < 3; ++i)
        {
            auto* lamp = KingdomArt::place(_pageRoot, "miracle-lamp", side*(252-32*i), 163+26*i, 3);
            lamp->setScale(lamp->getScaleX()*.53f);
            lamp->setOpacity(0);
            lamp->runAction(Sequence::create(DelayTime::create(i*.11f),
                Spawn::create(EaseSineIn::create(MoveTo::create(.64f, Vec2(side*28,205))),
                              Sequence::create(FadeIn::create(.13f),DelayTime::create(.29f),
                                               FadeOut::create(.22f),nullptr),nullptr),
                RemoveSelf::create(),nullptr));
        }
}

const char* oathStopText(Stop reason)
{
    switch (reason)
    {
    case Stop::Boss: return "首领来袭 · 等候神明";
    case Stop::Story: return "剧情 · 等候神明";
    case Stop::Tutorial: return "教学 · 等候神明";
    case Stop::Complete: return "已全部通关";
    case Stop::Breach: return "城破停机";
    case Stop::Manual: return "主动召回";
    case Stop::Takeover: return "接管后收队";
    case Stop::Disabled: return "权限关闭";
    case Stop::Reward: return "待领首通奖励";
    case Stop::Vigil: return "已到离线时限 · 守军回城坚守";
    case Stop::Changed: return "关卡已变更";
    default: return "本场记录";
    }
}

void OathView::dialog(float height)
{
    close();
    _modal=true;
    _panel->setVisible(true);
    _frame=PanelArt::create();
    _pageRoot->addChild(_frame);
    _frame->fill({-2000,-2000},{2000,2000},KingdomPanel::shade);
    KingdomPanel::frame(_frame,{-314,-height/2,628,height});
}

void OathView::summons(Attendance reason,int stage)
{
    dialog(780);
    const bool boss=reason==Attendance::Boss;
    label(StringUtils::format("第 %d 关   ·   守钟人的急信",stage),0,322,23,KingdomPanel::pale);
    KingdomPanel::divider(_frame,{0,281},482);
    KingdomArt::place(_pageRoot,"aura",0,154,1);
    if (boss)
    {
        auto* lord=MonsterView::create();
        _pageRoot->addChild(lord,2);
        lord->setPosition(0,72);
        lord->show(MonsterType::Boss,61,false);
        lord->runAction(RepeatForever::create(Sequence::create(
            EaseSineInOut::create(MoveBy::create(1.8f,{0,7})),
            EaseSineInOut::create(MoveBy::create(1.8f,{0,-7})),nullptr)));
    }
    else KingdomPanel::crest(_frame,{0,154},1.35f);
    label(boss?monsterEntry(MonsterType::Boss).name:"王城在等您",0,12,34,KingdomPanel::gold);
    label(boss?"雾谷沉入黑暗，雾中升起一顶王冠。":"城门前的灯火，正一盏盏亮起。",0,-57,23);
    label(boss?"守钟人敲响第三声钟，城头的弓手齐齐抬头。":"守军已在城墙上列队，等您到来。",0,-98,22);
    label(boss?"「请您与我们一起守到天明。」":"「请您亲临，见证这一刻。」",0,-148,24,KingdomPanel::gold);
    label("请亲临战场守到胜利，可全程由自动机执弓",0,-215,19,KingdomPanel::pale);
    button("稍后再战",-134,-302,230,{Command::Decline});
    button("降临守城",126,-302,255,{Command::Answer},oath_art::FAITH);
}

void OathView::receipt(const OfflineJournal& journal,int index,bool arriving,const WatchStatus* watch)
{
    const auto& rows=journal.entries();
    if (index<0 || index>=int(rows.size())) return;
    const bool monitoring = _monitor;
    dialog(864);
    _monitor = monitoring;
    const auto& r=rows[index];
    const std::time_t when=r.returnedAt/1000;
    char stamp[40]={};
    if (const auto* time=std::localtime(&when)) std::strftime(stamp,sizeof(stamp),"%m/%d  %H:%M",time);
    label(arriving?"恭迎神明归来 · 离线战报":"离线记录",0,365,32,KingdomPanel::ivory);
    label(stamp,0,317,18,KingdomPanel::pale);
    KingdomPanel::divider(_frame,{0,287},515);
    KingdomArt::place(_pageRoot,"aura",-144,193,1)->setScale(.59f);
    KingdomArt::place(_pageRoot,"cart",-144,180,2)->setScale(.78f);
    label(StringUtils::format("入库净额    %+" PRId64,r.netCoins()),88,218,27,
          r.netCoins()<0?V::WARNING:KingdomPanel::gold);
    label(StringUtils::format("守住 %d 场   ·   %s %" PRId64 " 金币",r.wins,arriving?"在途":"当时在途",r.transit),
          88,165,20,KingdomPanel::pale);
    KingdomPanel::inset(_frame,{-270,-84,540,190});
    const auto stat=[&](int col,const std::string& frame,const char* title,int amount) {
        const float x=(col-1)*170.f;
        auto* icon=IconView::create();
        _pageRoot->addChild(icon,2);
        icon->setPosition(x,55);
        oath_art::showIcon(icon,frame,23);
        label(title,x,0,18,KingdomPanel::pale);
        label(StringUtils::format("+%d",amount),x,-43,23);
    };
    stat(0,V::currencyFrame(Currency::Crystals,10),"水晶",r.crystals);
    stat(1,oath_art::FAITH,"信仰",r.faith);
    stat(2,IconFrames::RESULT_TARGET,"经验",r.experience);
    label(StringUtils::format("运回 %" PRId64 "    搜集损耗 %" PRId64 "    途损 %" PRId64 "    洗劫 %d",r.delivered,r.costs,r.lost,r.raided),
          0,-128,19,KingdomPanel::pale);
    const bool rescue = watch && watch->crisis;
    std::string status = StringUtils::format("第 %d 关   ·   %s",r.stage,
        r.stop==Stop::None?(arriving?"派遣继续":"当时仍在派遣"):oathStopText(r.stop));
    if (watch)
    {
        if (watch->regroup)
            status = StringUtils::format("整队搜集中   ·   %d 秒后出征第 %d 关",watch->regroup,watch->stage);
        else
            status = StringUtils::format("第 %d 关   ·   第 %d 波   ·   城墙 %d%%",watch->stage,watch->wave,watch->wall);
    }
    label(status,0,-188,22,rescue?V::WARNING:KingdomPanel::gold);
    if (arriving) label(rescue?"城墙告急，守军盼您接弓！":"已记入「守誓钟楼 · 战报 · 离线记录」",0,-261,19,KingdomPanel::pale);
    else
    {
        button("较新",-175,-264,150,{Command::History,oath::Action::Auto,index-1},"",index>0);
        label(StringUtils::format("%d / %d",index+1,int(rows.size())),0,-264,20);
        button("较早",175,-264,150,{Command::History,oath::Action::Auto,index+1},"",index+1<int(rows.size()));
    }
    if (arriving && rescue)
    {
        button("继续守城",-141,-356,240,{Command::DismissReceipt});
        button("紧急降临",129,-356,264,{Command::Rescue},oath_art::FAITH);
    }
    else button(arriving?"我知道了":"返回战报",0,-356,304,{Command::DismissReceipt});
}

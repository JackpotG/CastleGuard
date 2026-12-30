#include "UI/GuideOverlay.h"
#include "UI/KingdomArt.h"
#include "UI/KingdomPanel.h"

#include <cmath>

using namespace ax;
namespace
{
using T = GuideTarget;
struct Hint
{
    const char* title;
    const char* text;
    bool inspect = false;  // 只讲解有代价的操作，确认由引导层消费。
};

Hint hint(T step)
{
    switch (step)
    {
    case T::Gate: return {"北门告急", "你是圣弓的主人。点城门上的关牌，去城头迎敌。"};
    case T::Hold: return {"拉满弓弦", "按住发光处别松手，连射两轮。打中敌人，守住城墙。"};
    case T::Drag: return {"移弓追敌", "按住发光处，左右拖动手指。弓会跟着你的指尖转向。"};
    case T::SpellSlot: return {"唤醒法术", "点右侧亮起的法术。施法会消耗蓝条，冷却后才能再用。"};
    case T::Cast: return {"选定落点", "按住敌人附近，拖动调整范围，松手施放法术。"};
    case T::Pause: return {"暂歇片刻", "左上是城墙耐久和法力。点右上角暂停，看看如何回城。"};
    case T::Resume: return {"回到城头", "这里可以回城或重开本关。点继续战斗，接着守城。"};
    case T::Home: return {"守城有功", "战利品已入库。点王城，回去看看城里有了什么变化。"};
    case T::Choices: return {"三选一", "任选一项。看清每项效果后，点自己想要的奖励。"};
    case T::Workshop: return {"工坊开炉", "城里人把金币和水晶送来了。点城堡工坊，看看能做什么。"};
    case T::Strength: return {"基础属性", "点力量，查看每一箭能多打多少伤害。"};
    case T::Price: return {"看清花费", "下方列出强化前后的变化和费用。点亮框继续，本次不购买。",true};
    case T::Research: return {"法术研究", "点法术研究。沿连线可以查到学习新法术的条件。"};
    case T::Fireball: return {"火球", "点火球，看看它的作用范围与法力消耗。"};
    case T::Loadout: return {"携带法术", "已学的法术可放入下方三个携带位。点亮框继续，保留当前搭配。",true};
    case T::Defense: return {"城防强化", "点城防强化。魔法塔能帮你射击，熔岩能灼伤来敌。"};
    case T::Wall: return {"守住城墙", "点城墙，查看耐久与下一级效果。耐久耗尽便会失守。"};
    case T::LeaveShop: return {"整备完毕", "点右上角回城。下次再来时，按自己的打法决定先升哪一项。"};
    case T::Archive: return {"守城书阁", "守军画下了每一种敌人。点书阁，翻开守城手记。"};
    case T::Enemy: return {"敌情速查", "点持盾兵的画像，看看怎样对付它的木盾。"};
    case T::Boss: return {"首领招式", "点首领。看清雾冠领主抬起双拳的动作，记住攻击时机。"};
    case T::Stories: return {"城中见闻", "点王城纪事，看看钟声、灯火和归城的车队。"};
    case T::Strike: return {"试射破盾", "点试射，观察木盾的变化。连续命中能破盾，法术可穿盾。"};
    case T::LeaveBook: return {"收好手记", "点右上角回城。以后遇到难对付的敌人，可以再来查战法。"};
    case T::Tower: return {"守誓钟楼", "守钟匠的木臂已经做好。点钟楼，看看守钟匠能帮上什么忙。"};
    case T::Orders: return {"交接圣弓", "装配自动机后可设操弓指令。自主出征会有战损。点亮框继续。",true};
    case T::Parts: return {"机件", "点机件。整机进阶会解锁更多零件，受损的零件可以修复。"};
    case T::Drive: return {"传动装置", "点这枚机件，看看它影响哪项动作、需要怎样的整机。"};
    case T::Miracles: return {"万家灯火", "点「神迹与归途」。三支神迹供你接弓作战，归途守护派遣车队。"};
    case T::Pray: return {"祈福与上供", "点祈福查看可得的信仰。上供后可研习神迹，本次只查看。"};
    case T::Report: return {"车队归程", "点战报。自主作战后在这里核对运回的物资和机件损伤。"};
    case T::LeaveTower: return {"回到广场", "点右上角关闭钟楼。城里人正等你去看最后一盏灯。"};
    case T::Fountain: return {"泉心映灯", "点喷泉，看看万家灯火怎样汇入圣弓。"};
    case T::Auto: return {"钟楼接防", "点「自动」交给守军。点「降临」或轻触战场即可亲自操弓。点亮框继续。",true};
    case T::Miracle: return {"施展神迹", "此处能唤起携带的神迹。点亮框继续，把施放机会留给自己。",true};
    case T::None: return {"",""};
    }
    return {"",""};
}
}

bool GuideOverlay::init()
{
    if (!Node::init()) return false;
    _mask = PanelArt::create();
    addChild(_mask);
    _title = KingdomArt::label(this, "", 0, 0, 25, KingdomPanel::gold);
    _body = KingdomArt::label(this, "", 0, 0, 23, KingdomPanel::ivory);
    _title->setAnchorPoint({0,.5f});
    _body->setAnchorPoint({0,.5f});
    _skip = KingdomArt::label(this, "", 0, 0, 20, KingdomPanel::ivory);
    _skipAll = KingdomArt::label(this, "跳过全部", 0, 0, 20, KingdomPanel::pale);
    _hand = KingdomArt::place(this, "guide-hand", 0, 0, 4);
    _wave = KingdomArt::place(this, "ripple", 0, 0, 3);
    // 比按钮和场景全触点监听先处理。被拦截的触点直到抬起或取消都不再下发。
    auto* guard = EventListenerTouchOneByOne::create();
    guard->setSwallowTouches(true);
    guard->onTouchBegan = [this](Touch* t, Event*) { return consume(t); };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(guard, this);
    hide();
    return true;
}

bool GuideOverlay::consume(Touch* touch)
{
    if (!isVisible()) return false;
    const auto p = touch->getLocation();
    if (_skipRect.containsPoint(p)) _callback(Action::Skip);
    else if (_allRect.containsPoint(p)) _callback(Action::SkipAll);
    else if (_area.containsPoint(p))
    {
        if (!_readOnly) return false;
        _callback(Action::Acknowledge);
    }
    return true;
}

void GuideOverlay::hide()
{
    _target = T::None;
    setVisible(false);
}

void GuideOverlay::show(const GuideProgress& progress, Rect area, Rect viewport, float dt)
{
    if (_target != progress.target() || !_screen.equals(viewport) || !_area.equals(area))
    {
        if (_target != progress.target())
        {
            _elapsed = 0;
            AXLOGI("[FirstWatch] lesson={} step={}/{} target={} x={} y={} width={} height={}",
                   int(progress.lesson()), progress.number(), progress.total(), int(progress.target()),
                   area.origin.x, area.origin.y, area.size.width, area.size.height);
        }
        _target = progress.target();
        _field = _target == T::Hold || _target == T::Drag || _target == T::Cast ||
                 _target == T::SpellSlot || _target == T::Pause || _target == T::Auto || _target == T::Miracle;
        _screen = viewport;
        _area = area;
        layout(progress);
    }
    setVisible(true);
    animate(dt);
}

void GuideOverlay::layout(const GuideProgress& progress)
{
    const auto copy = hint(_target);
    _readOnly = copy.inspect;
    _mask->clear();
    const float l = _area.getMinX(), r = _area.getMaxX(), b = _area.getMinY(), t = _area.getMaxY();
    const float x = _screen.getMidX(), low = _screen.getMinY(), top = _screen.getMaxY();
    const Color4F shade(.025f,.057f,.10f,.65f);
    _mask->fill(_screen.origin, {_screen.getMaxX(), b}, shade);
    _mask->fill({_screen.getMinX(), t}, _screen.origin + _screen.size, shade);
    _mask->fill({_screen.getMinX(), b}, {l,t}, shade);
    _mask->fill({r,b}, {_screen.getMaxX(),t}, shade);
    _mask->border({l,b}, {r,t}, Color4F(1,.80f,.40f,1), 1.5f);
    for (float u : {l,r})
        for (float v : {b,t})
            _mask->line({u-3,v-3}, {u+3,v+3}, Color4F(1,.93f,.66f,1), 8);

    const float w = std::min(604.f, _screen.size.width - 32);
    _body->setString(copy.text);
    _body->setDimensions(w - 56, 0);
    const float h = 91 + _body->getContentSize().height;
    // 暂停和结算需要看清整组按钮与奖励，提示留在弹窗上方的空白处。
    const bool modal = _target == T::Home || _target == T::Resume;
    const float preferred = modal ? top - h - 100 : (t - low < top - b ? t + 58 : b - h - 110);
    const float y = std::clamp(preferred, low + 12, top - h - 12);
    KingdomPanel::inset(_mask, {x - w*.5f,y,w,h});
    _title->setString(progress.total() == 1 ? copy.title :
        StringUtils::format("%d / %d   %s", int(progress.number()), int(progress.total()), copy.title));
    _title->setPosition(x - w*.5f + 28, y + h - 39);
    _body->setPosition(x - w*.5f + 28, y + (h - 50)*.5f);
    const float edge = x + w*.5f - 20;
    _skipRect = {edge - 238.f, y+h-65, 120, 52};
    _allRect = {edge-112, y+h-65, 112, 52};
    _skip->setString("略过本节");
    _skip->setPosition(_skipRect.getMidX(), _skipRect.getMidY());
    _skipAll->setPosition(_allRect.getMidX(), _allRect.getMidY());
    KingdomPanel::button(_mask, _skipRect, KingdomPanel::Button::Secondary);
}

void GuideOverlay::animate(float dt)
{
    _elapsed = std::fmod(_elapsed + dt, 1.55f);
    const float u = _elapsed / 1.55f;
    const float press = std::clamp(std::min((u - .08f) * 8, (.86f - u)*6), 0.f, 1.f);
    const float dx = _target == T::Drag ? -54 * std::sin(u * 6.283f) : 0;
    // 只读步骤避开右下的购买按钮。三选一沿整列按钮指示，不替玩家选中一项。
    const bool inspect = _readOnly && _area.size.width > 260;
    const bool choices = _target == T::Choices;
    const float x = choices ? _area.getMaxX() - 86 : _area.getMidX() + dx;
    const float y = choices ? _area.getMidY() + (_area.size.height + 14) / 3 * (1 - std::floor(3*u)) :
        inspect ? _area.getMinY() + 12 : _area.getMidY() - std::min(26.f, _area.size.height * .23f);
    const float scale = .46f - .06f * press;
    _hand->setPosition(x + 10 * (1-press), y - 15 * (1-press));
    _hand->setScale(x > _screen.getMidX() ? -scale : scale, y - _screen.getMinY() < 100 ? -scale : scale);
    _wave->setPosition(x,y);
    _wave->setScale(.09f + .31f*u);
    _wave->setOpacity(static_cast<uint8_t>(235*press*(1-u)));
}

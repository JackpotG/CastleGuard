#include "UI/WatchReview.h"
#include "UI/OathView.h"
#include "UI/IconView.h"
#include "UI/KingdomArt.h"
#include "UI/KingdomPanel.h"
#include "UI/MonsterView.h"
#include "UI/OathArt.h"
#include "UI/IconFrames.h"

using namespace ax;
using namespace oath;
namespace V = UpgradeVisuals;

namespace watch_review
{
const char* priority(Policy policy)
{
    constexpr const char* names[] = {"临墙","高速","远程","治疗","残血","爆破","避盾","密集"};
    return names[int(policy)];
}

const char* material(int tier)
{
    constexpr const char* names[] = {"未装配", "木制", "青铜", "精钢", "精密", "魔导", "圣铸"};
    return names[tier];
}

namespace
{
const char* operatorName(Control control)
{
    switch (control)
    {
    case Control::Automatic: return "自动守城";
    case Control::Shared: return "轮流执弓";
    case Control::Rescue: return "危城降临";
    default: return "神明亲征";
    }
}

std::string controlLine(const WatchEntry& e)
{
    if (e.control == Control::Divine) return operatorName(e.control);
    const char* mode = e.control == Control::Automatic && e.route == Order::Rest ?
        "亲征 · 自动执弓" : operatorName(e.control);
    return StringUtils::format("%s   ·   %s自动机   ·   优先%s", mode, material(e.tier), priority(e.policy));
}

std::string sealLine(const WatchStats& s)
{
    if (!s.broken()) return s.blockedArrows ? StringUtils::format("魔封挡下 %d 支箭", s.blockedArrows) : "魔封尚未击破";
    if (s.playerSpells == s.broken()) return StringUtils::format("神明施法破封 %d 次", s.playerSpells);
    if (s.tower == s.broken()) return StringUtils::format("魔法塔破封 %d 次", s.tower);
    if (s.machineSpells == s.broken()) return StringUtils::format("守军施法破封 %d 次", s.machineSpells);
    if (s.miracle == s.broken()) return StringUtils::format("神迹破封 %d 次", s.miracle);
    return StringUtils::format("合力破封 %d 次", s.broken());
}

std::string sealSources(const WatchStats& s)
{
    if (!s.broken()) return "用伤害法术或魔法塔击碎青色光障";
    if (s.broken() == s.playerSpells || s.broken() == s.machineSpells || s.broken() == s.tower || s.broken() == s.miracle)
        return sealLine(s);
    std::string text;
    const auto add = [&](const char* who, int n) {
        if (!n) return;
        if (!text.empty()) text += "  ·  ";
        text += StringUtils::format("%s %d", who, n);
    };
    add("神明施法", s.playerSpells);
    add("魔法塔", s.tower);
    add("守军施法", s.machineSpells);
    add("神迹", s.miracle);
    return text;
}

std::string runners(const WatchStats& s)
{
    return StringUtils::format("快速怪 %d 只，%d 只贴墙", s.runners, s.reached);
}

std::string targeting(const WatchStats& s)
{
    if (!s.machine.shots) return "同一只快速怪只计一次贴墙";
    if (!s.mixedVolleys) return "自动机放箭时，快怪与其他敌人未同场";
    return StringUtils::format("混战时，%d / %d 轮瞄准快速怪", s.atRunners, s.mixedVolleys);
}

std::string volleys(const WatchStats& s)
{
    return StringUtils::format("神明 %d / %d     ·     自动机 %d / %d",
        s.player.hits, s.player.shots, s.machine.hits, s.machine.shots);
}

std::string bossResult(const BossRecord& boss)
{
    if (!boss.volleys) return boss.defeated ? "齐射前击破首领" : "首领仍在场";
    return StringUtils::format("%s  ·  齐射 %d 轮", boss.defeated ? "首领已破" : "首领仍在场", boss.volleys);
}

std::string bossTiming(const BossRecord& boss)
{
    if (boss.volleys) return StringUtils::format("首次齐射 %.1f 秒  ·  在场 %.1f 秒",
                                               boss.firstVolleyMs / 1000., boss.durationMs / 1000.);
    return StringUtils::format("在场 %.1f 秒   ·   未齐射", boss.durationMs / 1000.);
}

std::string spellResult(const BossRecord& boss)
{
    return StringUtils::format("法术命中 %d 段%s", boss.spellHits,
        boss.lethalSpellAtFullHealth ? "   ·   满血击破" : "");
}
}

std::string summary(const WatchEntry& entry)
{
    const auto& s = entry.stats;
    if (s.boss && s.boss->defeated && !entry.victory && s.seals && !s.broken())
        return "首领已破  ·  " + sealLine(s);
    if (s.boss)
        return bossResult(*s.boss) + StringUtils::format("  ·  法术命中 %d 段", s.boss->spellHits);
    if (s.seals)
    {
        if (!s.broken()) return sealLine(s) + "  ·  可用伤害法术或魔法塔破封";
        return sealLine(s) + StringUtils::format("  ·  城墙余 %d%%", entry.wall);
    }
    if (s.runners)
    {
        auto order = entry.control == Control::Automatic ?
            std::string("优先") + priority(entry.policy) : operatorName(entry.control);
        return order + "  ·  " + runners(s);
    }
    return StringUtils::format("%s  ·  第 %d 波  ·  城墙余 %d%%", operatorName(entry.control), entry.wave, entry.wall);
}
}

namespace
{
using namespace watch_review;

void portrait(Node* root, const WatchStats& s)
{
    const Vec2 center(-185,199);
    auto* glow = KingdomArt::place(root, "aura", center.x, center.y, 1);
    glow->setScale(.77f);
    auto* dial = KingdomArt::place(root, "oath-dial-outer", center.x, center.y, 1);
    dial->setScale(.56f);
    dial->setOpacity(155);
    dial->runAction(RepeatForever::create(RotateBy::create(55, 360)));
    if (s.boss || s.seals || s.runners)
    {
        auto* enemy = MonsterView::create();
        root->addChild(enemy, 2);
        enemy->setPosition(center - Vec2(0,47));
        const auto type = s.boss ? MonsterType::Boss : s.seals ? MonsterType::Shield : MonsterType::Fast;
        enemy->show(type, s.boss ? 38 : 47, type == MonsterType::Shield);
    }
    else
    {
        auto* wall = IconView::create();
        root->addChild(wall, 2);
        wall->setPosition(center);
        oath_art::showIcon(wall, IconFrames::progression("city_wall"), 46);
    }
}

void line(Node* root, const std::string& text, float y, int size, Color4B color)
{
    auto* label = KingdomArt::label(root, text, 85, y, size, color, 3);
    KingdomArt::fit(label, text, 361);
}

void highlight(Node* root, const WatchEntry& entry)
{
    const auto& s = entry.stats;
    portrait(root, s);
    if (s.boss)
    {
        line(root, bossResult(*s.boss), 250, 26, KingdomPanel::gold);
        line(root, bossTiming(*s.boss), 201, 21, V::TEXT);
        line(root, spellResult(*s.boss), 155, 20, V::MUTED);
    }
    else if (s.seals)
    {
        const char* title = !s.broken() ? "魔封未破" : s.broken() == s.seals ? "魔封尽破" : "仍有魔封";
        line(root, title, 250, 27, KingdomPanel::gold);
        line(root, StringUtils::format("已破 %d / %d   ·   挡箭 %d 支", s.broken(), s.seals, s.blockedArrows),
             201, 21, V::TEXT);
        line(root, sealSources(s), 155, 20, V::MUTED);
    }
    else if (s.runners)
    {
        line(root, "快速怪拦截", 250, 27, KingdomPanel::gold);
        line(root, runners(s), 201, 23, V::TEXT);
        line(root, targeting(s), 155, 19, V::MUTED);
    }
    else
    {
        line(root, entry.victory ? "城门依旧屹立" : "守军退回城内", 250, 26, KingdomPanel::gold);
        line(root, StringUtils::format("第 %d 波   ·   城墙余 %d%%", entry.wave, entry.wall), 201, 22, V::TEXT);
        line(root, "共射出 " + std::to_string(int64_t(s.player.shots) + s.machine.shots) + " 支箭", 155, 20, V::MUTED);
    }
}

void appendDetail(std::string& text, const std::string& detail)
{
    if (!text.empty()) text += "    ·    ";
    text += detail;
}

std::string defenses(const WatchEntry& entry)
{
    std::string text;
    const auto& s = entry.stats;
    if (entry.setup)
    {
        const auto& setup = *entry.setup;
        if (setup.towers || s.seals)
            appendDetail(text, StringUtils::format("魔法塔 %d 座", setup.towers));
        if (entry.control != Control::Divine && (setup.winchEfficiency < 100 || !s.seals))
            appendDetail(text, StringUtils::format("绞盘效率 %d%%", setup.winchEfficiency));
    }
    if (s.boss && s.seals) appendDetail(text, sealLine(s));
    if ((s.seals || s.boss) && s.runners) appendDetail(text, runners(s));
    return text;
}

std::string changes(const WatchEntry& entry, const WatchEntry& prior)
{
    if (!prior.setup || !entry.setup) return {};
    const auto& a = *prior.setup;
    const auto& b = *entry.setup;
    std::string text;
    if (a.towers != b.towers)
        appendDetail(text, StringUtils::format("魔法塔 %d → %d 座", a.towers, b.towers));
    if (prior.control != Control::Divine && entry.control != Control::Divine && a.winchEfficiency != b.winchEfficiency)
        appendDetail(text, StringUtils::format("绞盘效率 %d%% → %d%%", a.winchEfficiency, b.winchEfficiency));
    return text;
}

std::string comparison(const WatchEntry& entry, const WatchEntry& prior)
{
    const auto& a = prior.stats;
    const auto& b = entry.stats;
    std::string line = StringUtils::format("城墙 %d%% → %d%%", prior.wall, entry.wall);
    if (a.boss && b.boss)
        line += StringUtils::format("   ·   齐射 %d → %d 轮   ·   法术命中 %d → %d 段",
                                    a.boss->volleys, b.boss->volleys, a.boss->spellHits, b.boss->spellHits);
    else if (a.seals && b.seals)
        line += StringUtils::format("    ·    破封 %d/%d → %d/%d", a.broken(), a.seals, b.broken(), b.seals);
    else if (a.runners && b.runners)
        line += StringUtils::format("    ·    贴墙 %d/%d → %d/%d", a.reached, a.runners, b.reached, b.runners);
    return line;
}
}

void OathView::review(const WatchHistory& history, int index)
{
    using namespace watch_review;
    const auto& rows = history.entries();
    if (index < 0 || index >= int(rows.size())) return;
    const auto& e = rows[index];
    const auto& s = e.stats;
    dialog(974);
    const char* route = e.route == Order::Advance ? "连续推进" : e.route == Order::Repeat ? "重守" : "单局";
    label("战斗回顾",0,428,32,KingdomPanel::ivory);
    label(StringUtils::format("第 %d 关   ·   %s   ·   第 %d 波   ·   %s",
          e.stage, route, e.wave, e.victory ? "守城成功" : "城墙失守"),0,371,22,e.victory ? V::GREEN : V::WARNING);
    KingdomPanel::divider(_frame,{0,332},530);
    KingdomPanel::inset(_frame,{-279,94,558,210});
    highlight(_pageRoot,e);
    label(controlLine(e),0,55,23,KingdomPanel::gold);
    label(StringUtils::format("城墙 %d%%", e.wall),-209,-3,20,V::TEXT);
    _frame->fill({-135,-10},{251,4},{.04f,.08f,.11f,1});
    if (e.wall)
        _frame->fill({-135,-10},{-135 + 3.86f*e.wall,4},Color4F(e.wall <= 30 ? V::WARNING : V::GREEN));
    label("命中 / 出箭      " + volleys(s),0,-53,20,V::TEXT);
    if (auto text = defenses(e); !text.empty()) label(text,0,-94,20,V::MUTED);
    KingdomPanel::divider(_frame,{0,-127},524);
    if (const auto* older = history.previous(index))
    {
        const auto change = changes(e,*older);
        label("上次同关    " + controlLine(*older),0,-164,19,KingdomPanel::pale);
        if (!change.empty()) label(change,0,-202,19,V::MUTED);
        label(comparison(e,*older),0,change.empty() ? -220 : -242,22,KingdomPanel::gold);
    }
    else
    {
        label("近期没有更早的同关战果",0,-169,21,KingdomPanel::pale);
        label("重守这一关，可在这里对照两场表现",0,-216,19,V::MUTED);
    }
    const int count = int(rows.size());
    if (count > 1)
    {
        button("更早一场",-171,-303,193,{Command::Review,oath::Action::Auto,index+1},"",index+1<count);
        label(StringUtils::format("%d / %d", index+1, count),0,-303,20,V::MUTED);
        button("较新一场",171,-303,193,{Command::Review,oath::Action::Auto,index-1},"",index>0);
    }
    else
        label(StringUtils::format("钟楼保留最近 %d 场战果", int(WatchHistory::capacity)),0,-303,19,V::MUTED);
    button("返回战报",0,-397,284,{Command::Page,oath::Action::Auto,3});
}

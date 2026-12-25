#include "Battle/MonsterCatalog.h"

#include <algorithm>
#include <bitset>

MonsterEntry monsterEntry(MonsterType type)
{
    switch (type)
    {
    case MonsterType::Normal: return {"普通怪", "贴墙才会抬爪，趁它挥下前把它击退。", "第一次站上城墙，我只看见两眼火光。"};
    case MonsterType::Fast: return {"快速怪", "它会越过前排，先拦下跑得最快的那只。", "守钟人还没喊完第二声，它就赶过了同伴。"};
    case MonsterType::Ranged: return {"远程怪", "它会在远处停步，举弓时就要还击。", "那天没有怪物抵达墙根，门上却钉满了箭。"};
    case MonsterType::Buckler: return {"持盾兵", "连射击碎木盾，再攻击本体。魔法可以穿盾。", "裂缝里露出一只眼睛。弓手又搭上了一支箭。"};
    case MonsterType::Shield: return {"魔封盾兵", "青色光障免疫物理伤害，用法术破封再射。", "第一支箭在青光里折了，第二支也是。"};
    case MonsterType::Ghost: return {"幽灵怪", "隐身时箭会穿过，等它现身再射。", "哨兵盯着一双蓝眼睛，直到雾里空无一物。"};
    case MonsterType::Bomber: return {"自爆怪", "撞墙时会爆炸，趁引信还远就拦住它。", "匠人从裂开的墙砖里，挑出半截焦黑的引信。"};
    case MonsterType::Flyer: return {"飞行怪", "它出手前会短暂悬停，瞄准双翼之间。", "树梢的影子停了，老弓手说，就是现在。"};
    case MonsterType::Splitter: return {"分裂怪", "它倒下后会分裂，留意两侧的小怪。", "我在名册上划掉一笔，又添了两笔。"};
    case MonsterType::Aegis: return {"护符怪", "金环能挡一次伤害，击破后继续追射。", "金光碎了。城头有人喊，别松弦！"};
    case MonsterType::Summoner: return {"召唤怪", "先打持杖的召唤怪，阻止它不断增兵。", "每当紫色的杖尖亮起，远处就又多了脚步声。"};
    case MonsterType::Healer: return {"治疗怪", "它能为附近同伴疗伤，优先瞄准白十字。", "白光从队尾闪过。刚才跛着的那只跑了起来。"};
    case MonsterType::Rager: return {"狂暴怪", "它伤得越重跑得越快，集中火力逐个击破。", "挨了一箭后，它脚下的尘土反倒扬得更高。"};
    case MonsterType::Boss: return {"雾冠领主", "它举起双拳时集中射击，小心三道冠焰。", "雾里露出王冠的那天，守钟人敲了三声急钟。"};
    case MonsterType::Count: break;
    }
    return {"待考", "", ""};
}

MonsterCatalog::MonsterCatalog(const std::vector<LevelConfig>& levels)
{
    constexpr auto count = static_cast<size_t>(MonsterType::Count);
    std::bitset<count> known;
    const auto record = [&](MonsterType type, size_t stage) {
        const auto index = static_cast<size_t>(type);
        if (index >= count || known.test(index)) return;
        known.set(index);
        std::string place;
        if (stage)
        {
            place = levels[stage - 1].name;
            const auto separator = place.find(" · ");
            if (separator != std::string::npos) place.erase(0, separator + std::string(" · ").size());
        }
        _sections[isBossMonster(type) ? 1 : 0].push_back({type, static_cast<int>(stage), std::move(place)});
    };
    for (size_t i = 0; i < levels.size(); ++i)
        for (const auto& wave : levels[i].waves)
            for (const auto& group : wave.groups)
            {
                if (!_flank && group.from != "spawn") _flank = i + 1;
                if (group.types.empty()) record(group.type, i + 1);
                for (const auto type : group.types) record(type, i + 1);
            }
    for (size_t i = 0; i < count; ++i)
        record(static_cast<MonsterType>(i), 0);  // 已有造型、尚未排入关卡的类型也有独立槽位。
}

size_t MonsterCatalog::pageCount(bool bosses) const
{
    return std::max<size_t>(1, (entries(bosses).size() + pageSize - 1) / pageSize);
}

const MonsterCatalog::Sighting* MonsterCatalog::slot(bool bosses, size_t page, size_t cell) const
{
    if (page >= pageCount(bosses) || cell >= pageSize) return nullptr;
    const auto& set = entries(bosses);
    const size_t index = page * pageSize + cell;
    return index < set.size() ? &set[index] : nullptr;
}

#pragma once

#include "Campaign/CampaignConfig.h"

// 怪物画像摆进圆形或方形小格时的取景：dx、dy 是相对格子中心的偏移，radius 是 MonsterView 的基准半径。
// 手记和结算页的小画像共用同一份，同一只怪在各处的构图一致。
struct MonsterPortraitFit
{
    float dx, dy, radius;
};

inline MonsterPortraitFit portraitFit(MonsterType type)
{
    switch (type)
    {
    case MonsterType::Boss: return {0, 17, 72};
    case MonsterType::Buckler: return {9, 1, 73};
    case MonsterType::Shield: return {0, 1, 71};
    case MonsterType::Aegis: return {0, -9, 70};
    case MonsterType::Ranged: return {-21, 0, 77};
    case MonsterType::Summoner: return {-14, 9, 74};
    case MonsterType::Bomber: return {5, 15, 71};
    case MonsterType::Flyer: return {0, -2, 73};
    case MonsterType::Rager: return {0, 11, 78};
    case MonsterType::Ghost: return {0, -8, 86};
    default: return {0, 0, 81};
    }
}

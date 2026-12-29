#pragma once
#include "Oath/TowerTree.h"
#include "UI/IconFrames.h"
#include "UI/OathArt.h"

namespace tower_icons
{
#define OATH_ICON(key, frame) inline constexpr const char* key=frame;
#define OATH_BRANCH(...)
#include "UI/OathIcons.def"
#undef OATH_ICON
#undef OATH_BRANCH

inline std::string frame(const oath::TowerTree& tree,int index)
{
    const auto& node=tree.nodes[index];
    if (!node.icon.empty())
    {
        const auto custom=IconFrames::progression(node.icon);
        if (IconSheet::find(custom)) return custom;
    }
    if (index<oath::TowerTree::Whole) return oath_art::part(index);
    if (index==oath::TowerTree::Whole) return machine;
    if (index>=oath::TowerTree::Builtins) return extra;
    static constexpr const char* branches[][4]={
#define OATH_ICON(...)
#define OATH_BRANCH(key, ...) {__VA_ARGS__},
#include "UI/OathIcons.def"
#undef OATH_ICON
#undef OATH_BRANCH
    };
    return branches[node.branch][(index-oath::TowerTree::Roots)%4];
}
}

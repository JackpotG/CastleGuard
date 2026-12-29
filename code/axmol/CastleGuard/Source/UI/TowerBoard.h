#pragma once
#include "Oath/OathProgress.h"
#include "UI/TreeConnectionRouter.h"

struct TowerBoard
{
    struct Wire
    {
        int from, to;
        bool supply;
        std::vector<TreeConnections::Point> points;
    };
    int rows=3;
    float scale=1;
    std::vector<int> cards;
    std::vector<TreeConnections::Point> centres;
    std::vector<Wire> wires;
    TowerBoard(const oath::TowerTree& tree,int branch);
};

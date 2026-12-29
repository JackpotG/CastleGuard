#include "UI/TowerBoard.h"
#include "UI/OathLayout.h"
using namespace oath;

TowerBoard::TowerBoard(const TowerTree& tree,int branch) : centres(tree.nodes.size())
{
    const bool machine=branch<0;
    std::vector<int> slots(tree.nodes.size(),-1);
    for(int i=0;i<int(tree.nodes.size());++i)
    {
        if(!tree.visible(i,branch)) continue;
        rows=std::max(rows,tree.nodes[i].row+1);
        slots[i]=int(cards.size());
        cards.push_back(i);
    }
    const float margin=machine ? layout::machineMargin : 0;
    if(machine) scale=std::min(layout::machineMaxPercent/100.f,(layout::machineStep(rows)-layout::machineGap)/108);
    std::vector<TreeConnections::Rect> bodies;
    for(int i:cards)
    {
        const auto& node=tree.nodes[i];
        const float x=margin/2+(node.x-.5f)*(layout::width-margin);
        const float y=layout::rowY(!machine,rows,node.row);
        centres[i]={x,y};
        bodies.push_back({x-61*scale,-y-54*scale,x+61*scale,-y+54*scale});
    }
    std::vector<TreeConnections::Edge> edges;
    auto connect=[&](int from,int to,bool supply) {
        if(slots[from]<0) return;
        edges.push_back({slots[from],slots[to]});
        wires.push_back({from,to,supply,{}});
    };
    for(int i:cards)
    {
        int supply=Machine::supplyPart(i);
        if(supply>=0) connect(supply,i,true);
        for(auto req:tree.nodes[i].prerequisites) if(req.index!=supply) connect(req.index,i,false);
    }
    auto routes=TreeConnections::route(bodies,edges,{}, {-317+margin,-357,317,machine ? layout::machineHeight/2.f-layout::machineCenter : 161.f},6,layout::sideClearance);
    auto sources=std::move(wires);
    wires.clear();
    for(size_t i=0;i<sources.size();++i)
    {
        const auto& e=sources[i];
        for(auto& path:routes[i].strokes)
        {
            for(auto& point:path) point.y=-point.y;
            wires.push_back({e.from,e.to,e.supply,std::move(path)});
        }
    }
}

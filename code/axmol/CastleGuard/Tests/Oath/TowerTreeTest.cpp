#include "Oath/OathProgress.h"
#include "UI/TowerBoard.h"
#include "UI/OathLayout.h"
#include "UI/TowerIcons.h"
#include <cmath>
#include "doctest/doctest.h"
#include "axmol.h"
#include "rapidjson/document.h"

using namespace oath;
namespace
{
TowerNode upgrade()
{
    TowerNode node;
    node.id="fast_draw";
    node.name="蓄力";
    node.row=6;
    node.x=.45f;
    node.prerequisites={{Ring,2},{Core,1}};
    node.prices={Token::Coins,{2,3},2};
    node.infinite=true;
    node.effects={{"turnBase",{.25,.75},.25},{"bossFaith",{1,2},0}};
    return node;
}
}

TEST_CASE("Tower cards use saved positions, reject collisions and fit an extra machine layer")
{
    TowerTree tree;
    REQUIRE(tree.valid());
    auto board=TowerBoard(tree,-1);
    REQUIRE(board.cards.size()==12);
    CHECK(board.centres[Ring].x==doctest::Approx(32-77*572./636));
    CHECK(board.centres[Ring].y==307);
    CHECK(board.wires.size()==4);
    for(int branch=0;branch<BRANCHES;++branch)
    {
        const TowerBoard miracles(tree,branch);
        REQUIRE(miracles.cards.size()==7);
        CHECK(miracles.wires.size()==4);
        CHECK(miracles.centres[TowerTree::miracle(branch,3)].y==-68);
    }
    tree.nodes[Ring].x=tree.nodes[Brake].x;
    CHECK_FALSE(tree.valid());
    tree.nodes[Ring].x=.38f;
    tree.nodes.push_back(upgrade());
    REQUIRE(tree.valid());
    board=TowerBoard(tree,-1);
    CHECK(board.cards.size()==13);
    CHECK(board.centres[Ring].x==doctest::Approx(32-.12*572));
    CHECK(board.centres.back().y==-190);
    CHECK(board.wires.size()>=6);
    tree.nodes.back().prerequisites={{TowerTree::Roots,1}};
    CHECK_FALSE(tree.valid());
    tree.nodes.back().prerequisites={{TowerTree::Builtins,1}};
    CHECK_FALSE(tree.valid());
    tree.nodes.back().prerequisites={{Ring,61}};
    CHECK_FALSE(tree.valid());
}

TEST_CASE("Tower rows leave the tabs and purchase area clear and route each incoming link separately")
{
    TowerTree tree;
    const TowerBoard machine(tree,-1);
    CHECK(machine.rows==6);
    for(int i=0;i<=PartCount;++i)
    {
        const auto pos=machine.centres[i];
        CHECK(pos.y+64*machine.scale<365);
        CHECK(pos.y-64*machine.scale>-239);
        for(int j=0;j<i;++j)
            CHECK((std::abs(pos.x-machine.centres[j].x)>132*machine.scale ||
                   std::abs(pos.y-machine.centres[j].y)>118*machine.scale));
    }
    REQUIRE(machine.wires.size()==4);
    for(const auto& w:machine.wires)
    {
        CHECK(machine.centres[w.from].y>machine.centres[w.to].y);
        CHECK(w.supply);
        REQUIRE(w.points.size()>=2);
        CHECK(w.points.front().y==machine.centres[w.from].y-54*machine.scale);
        // A skipped layer may require a side entry to keep the middle card clear.
        const auto end=w.points.back(), dest=machine.centres[w.to];
        const float dx=std::abs(end.x-dest.x), dy=std::abs(end.y-dest.y);
        CHECK(std::max(dx/61,dy/54)==doctest::Approx(machine.scale));
    }
    for(int b=0;b<BRANCHES;++b)
    {
        const TowerBoard branch(tree,b);
        const int root=TowerTree::miracle(b,0);
        CHECK(branch.centres[root].x==doctest::Approx(layout::columnX(b)));
        CHECK(branch.centres[root+1].x==doctest::Approx(-branch.centres[root+2].x));
        CHECK(branch.centres[root+3].x==0);
        CHECK(branch.centres[root].y-branch.centres[root+1].y==
              branch.centres[root+1].y-branch.centres[root+3].y);
        REQUIRE(branch.wires.size()==4);
        for(const auto& w:branch.wires)
        {
            REQUIRE(w.points.size()>=2);
            for(size_t j=1;j<w.points.size();++j)
                CHECK((std::abs(w.points[j-1].x-w.points[j].x)<.001f || std::abs(w.points[j-1].y-w.points[j].y)<.001f));
            if(w.to==root+3)
            {
                CHECK(w.points.back().x*branch.centres[w.from].x>0);
                CHECK(w.points.back().y==branch.centres[root+3].y+54);
            }
        }
        tree.nodes[root+3].row=3;
        TowerNode extra=upgrade();
        extra.branch=b;
        extra.row=2;
        extra.x=.5f;
        extra.prerequisites={{root,1}};
        tree.nodes.push_back(extra);
        REQUIRE(tree.valid());
        const TowerBoard dense(tree,b);
        REQUIRE(dense.wires.size()==5);
        CHECK(dense.centres[root].y+65<365);
        CHECK(dense.centres[root+3].y-65>oath::layout::prayerY+29);
        for(const auto& wire:dense.wires)
        {
            if(wire.to!=root+3) continue;
            bool passed=false;
            for(size_t j=1;j<wire.points.size();++j)
            {
                const auto a=wire.points[j-1],z=wire.points[j];
                if(a.y>dense.centres.back().y && z.y<dense.centres.back().y)
                {
                    CHECK(std::abs(a.x)>74);
                    passed=true;
                }
            }
            CHECK(passed);
        }
        tree.nodes.pop_back();
        tree.nodes[root+3].row=2;
    }
}

TEST_CASE("Tower prices, compound requirements, additive effects and storage follow node identity")
{
    Rollout rollout;
    auto& tree=rollout.economy.tree;
    tree.nodes.push_back(upgrade());
    const int extra=TowerTree::Builtins;
    tree.nodes[TowerTree::Whole].initialLevel=1;
    tree.nodes[Ring].initialLevel=2;
    tree.nodes[Ring].unlockStage=6;
    tree.nodes[extra].unlockStage=4;
    REQUIRE(tree.valid());
    Progress p;
    EconomyModel wallet(40);
    p.restore("",rollout,37);
    CHECK(p.machine.levels[Ring]==2);
    CHECK_FALSE(p.act(Action::Improve,Ring,wallet,5));
    CHECK_FALSE(p.act(Action::Grow,extra,wallet,4));
    CHECK_FALSE(p.act(Action::Grow,-1,wallet,4));
    CHECK_FALSE(p.act(Action::Grow,999,wallet,4));
    CHECK(wallet.totalCoins()==40);
    tree.nodes[extra].any=true;
    p.restore("",rollout,37);
    CHECK_FALSE(p.act(Action::Grow,extra,wallet,3));
    REQUIRE(p.act(Action::Grow,extra,wallet,4));
    CHECK(p.machine.tuning.turnBase==doctest::Approx(1.75));
    REQUIRE(p.act(Action::Grow,extra,wallet,4));
    CHECK(p.machine.tuning.turnBase==doctest::Approx(2.25));
    REQUIRE(p.act(Action::Grow,extra,wallet,4));
    CHECK(wallet.totalCoins()==30);
    CHECK(p.machine.tuning.turnBase==doctest::Approx(2.5));
    CHECK(p.rules.tuning.bossFaith==7);
    auto saved=p.encode();
    tree.nodes[extra].infinite=false;
    tree.nodes[Ring].initialLevel=5;
    p.restore(saved,rollout,22);
    CHECK(p.machine.levels[Ring]==2);
    CHECK(p.nodeLevel(extra)==2);
    CHECK(p.machine.tuning.turnBase==doctest::Approx(2.25));
    CHECK_FALSE(p.act(Action::Grow,extra,wallet,5));
    p.restore(p.encode(),Rollout{},22);
    CHECK(p.machine.tuning.turnBase==doctest::Approx(1.5));
    tree.nodes[extra].infinite=true;
    auto other=upgrade();
    other.id="other";
    other.x=.76f;
    tree.nodes.insert(tree.nodes.begin()+extra,other);
    p.restore(p.encode(),rollout,22);
    CHECK(p.nodeLevel(extra)==0);
    CHECK(p.nodeLevel(extra+1)==3);
    CHECK(p.machine.tuning.turnBase==doctest::Approx(2.5));
}

TEST_CASE("Tower miracle prerequisites gate the actual purchase and can change without resetting learned skills")
{
    Rollout rollout;
    auto& nodes=rollout.economy.tree.nodes;
    const int final=TowerTree::miracle(0,3);
    nodes[final].any=false;
    Progress p;
    EconomyModel wallet(50);
    p.restore("",rollout,30);
    p.faith.points=50;
    REQUIRE(p.act(Action::Offer,0,wallet));
    REQUIRE(p.act(Action::Learn,0,wallet));
    REQUIRE(p.act(Action::Learn,1,wallet));
    CHECK_FALSE(p.act(Action::Learn,3,wallet));
    REQUIRE(p.act(Action::Learn,2,wallet));
    REQUIRE(p.act(Action::Learn,3,wallet));
    nodes[final].prerequisites={{TowerTree::Roots,1}};
    p.restore("",rollout,31);
    p.faith.points=50;
    REQUIRE(p.act(Action::Offer,0,wallet));
    REQUIRE(p.act(Action::Learn,0,wallet));
    REQUIRE(p.act(Action::Learn,3,wallet));
    p.restore(p.encode(),rollout);
    CHECK(p.faith.learned(0,3));
}

TEST_CASE("Tower packaged planner graph round trips its layout, labels, purchases and connections")
{
    const auto raw=ax::FileUtils::getInstance()->getStringFromFile("config/oath.json");
    rapidjson::Document doc;
    doc.Parse(raw.c_str());
    REQUIRE(doc.HasMember("tree"));
    Rollout rollout;
    REQUIRE(rollout.parse(raw));
    auto& tree=rollout.economy.tree;
    for(const auto& n:doc["tree"].GetArray())
    {
        const int i=tree.index(n["id"].GetString());
        REQUIRE(i>=0);
        CHECK(tree.nodes[i].row==n["treeRow"].GetInt());
        CHECK(tree.nodes[i].x==doctest::Approx(n["treeX"].GetDouble()));
        CHECK(tree.nodes[i].prerequisites.size()==n["prerequisites"].Size());
        if(n.HasMember("name")) CHECK(tree.nodes[i].name==n["name"].GetString());
        if(n.HasMember("icon")) CHECK(tree.nodes[i].icon==n["icon"].GetString());
        if(n.HasMember("costs")) CHECK(tree.nodes[i].prices.costs.size()==n["costs"].Size());
    }
    doc["tree"][0]["treeRow"]=99;
    CHECK_FALSE(tree.read(doc["tree"]));
    CHECK(tree.valid());
    doc["tree"].PopBack();
    CHECK_FALSE(tree.read(doc["tree"]));
}

TEST_CASE("Tower effects use the workshop order and bounded exponential growth")
{
    Rollout rollout;
    auto& tree=rollout.economy.tree;
    auto node=upgrade();
    node.effects={{"turnBase",{2},2,"multiply","exponential"}};
    node.x=.15f;
    tree.nodes.push_back(node);
    node.id="offset";
    node.effects={{"turnBase",{1},0,"add"}};
    node.x=.5f;
    tree.nodes.push_back(node);
    node.id="replacement";
    node.effects={{"turnBase",{3},0,"set"}};
    node.x=.85f;
    tree.nodes.push_back(node);
    REQUIRE(tree.valid());
    Progress p;
    p.restore("",rollout,1);
    CHECK(p.machine.tuning.turnBase==doctest::Approx(1.5));
    p.growth.levels={{"fast_draw",2},{"offset",1},{"replacement",1}};
    p.restore(p.encode(),rollout);
    CHECK(p.machine.tuning.turnBase==doctest::Approx(16.0));
    p.growth.levels["fast_draw"]=100000;
    p.restore(p.encode(),rollout);
    CHECK(p.machine.tuning.turnBase==30);
    tree.nodes[TowerTree::Builtins].effects[0].operation="set";
    CHECK_FALSE(tree.valid());
}

TEST_CASE("Machine rows follow installation order and use the same icon frames as the editor")
{
    Machine m;
    TowerTree tree;
    const TowerBoard board(tree,-1);
    CHECK(board.cards.size()==PartCount+1);
    CHECK(tower_icons::frame(tree,TowerTree::Whole)=="oath/bell");
    CHECK(tower_icons::frame(tree,TowerTree::miracle(2,0))=="result/target");
    for(int i=0;i<PartCount;++i)
    {
        CHECK(tower_icons::frame(tree,i)=="oath/part-"+std::to_string(i));
        for(int j=0;j<PartCount;++j)
            if(m.requiredTier(i)<m.requiredTier(j)) CHECK(board.centres[i].y>board.centres[j].y);
    }
    for(int tier=1;tier<=6;++tier)
    {
        REQUIRE(m.promote());
        for(int i=0;i<PartCount;++i) CHECK((m.levels[i]>0)==(m.requiredTier(i)<=tier));
    }
}

#include "UI/OathArt.h"
#include "Oath/OathProgress.h"
#include <cmath>

using namespace ax;
namespace oath_art
{
namespace
{
// 与讨论演示共用弓心原点，原稿 y 向下。在烘焙时统一换算到游戏坐标。
const Color4F gold(.98f,.57f,.09f,1), wood(.61f,.28f,.06f,1), sun(1,.77f,.17f,1);
const Color4F pearl(1,1,.99f,1), enamel(1,.964f,.873f,1), gilt(1,.85f,.42f,1), edge(.37f,.17f,.06f,1);
const Color4F azure(.09f,.60f,.77f,1), ice(.71f,.91f,1,1), iron(.10f,.15f,.18f,1);
const Color4F bronze(.43f,.28f,.15f,1), metal(.48f,.53f,.54f,1), slate(.36f,.42f,.43f,1);
constexpr float PI = 3.14159265f;

struct Pen
{
    DrawNode* art;
    Vec2 center;
    Vec2 at(Vec2 p) const { return {p.x-center.x,center.y-p.y}; }
    void shape(std::initializer_list<Vec2> points, Color4F fill, Color4F line = {}, float width = 0) const
    {
        std::vector<Vec2> poly;
        for (auto p : points) poly.push_back(at(p));
        art->drawSolidPoly(poly.data(),poly.size(),fill);
        if (width) art->drawPoly(poly.data(),poly.size(),true,line,width);
    }
    void stroke(std::initializer_list<Vec2> points, Color4F color, float width) const
    {
        auto last = *points.begin();
        for (auto i = points.begin()+1; i != points.end(); ++i)
        {
            art->drawSegment(at(last),at(*i),width,color);
            last = *i;
        }
    }
    void disc(float x, float y, float r, Color4F color) const
    {
        art->drawSolidCircle(at({x,y}),r,0,48,color);
    }
    void rim(float x, float y, float r, Color4F color, float width) const
    {
        art->drawCircle(at({x,y}),r,0,80,false,color,width);
    }
    void facet(float x, float y, float w, float h) const
    {
        shape({{x,y-h},{x+w,y},{x,y+h},{x-w,y}},gilt,edge,1.1f);
        shape({{x,y-h*.78f},{x+w*.72f,y},{x,y+h*.78f},{x-w*.72f,y}},azure,iron,.65f);
        shape({{x,y-h*.74f},{x-w*.64f,y},{x,y+h*.63f}},ice);
        shape({{x,y-h*.74f},{x+w*.64f,y},{x,y-.08f*h}},pearl);
    }
    void star(float x, float y, float r) const
    {
        shape({{x-r,y},{x-r*.16f,y-r*.18f},{x,y-r*1.65f},{x+r*.16f,y-r*.18f},
               {x+r,y},{x+r*.16f,y+r*.18f},{x,y+r*1.65f},{x-r*.16f,y+r*.18f}},enamel,gold,.62f);
    }
    void glow(float x, float y, float r, Color4F color, float strength) const
    {
        color.a = strength/22;
        for (int k=1; k<=28; ++k) disc(x,y,r*k/28,color);
    }
};

void bowLimb(Pen p, float tip)
{
    const float mid = tip*.43f;
    p.shape({{0,-3},{20,-5},{36,-4},{51,mid-6},{66,tip-6},{76,tip-2},{82,tip-9},
             {80,tip+2},{75,tip+5},{62,tip+1},{48,mid+3},{34,6},{17,7},{0,5}},sun,edge,1.5f);
    p.shape({{9,0},{31,-2},{48,mid-4},{65,tip-4},{76,tip+1},{64,tip-1},{48,mid+.2f},{32,2},{15,4}},enamel);
    p.stroke({{17,5},{35,4},{49,mid+1},{65,tip-.8f}},wood,1.1f);
    p.shape({{34,-6},{40,-3},{36,7},{30,6}},gilt,edge,.9f);
    p.facet(35,.3f,3.7f,5.6f);
    p.shape({{67,tip-5},{75,tip-4},{83,tip-11},{80,tip},{76,tip+4},{72,tip+2}},gilt,edge,1);
    p.stroke({{74,tip-1},{81,tip-8}},pearl,1.1f);
}

void wingPlates(Pen p, float lift)
{
    for (int i=2; i>=0; --i)
    {
        const float reach=34+21*lift+i*(2+lift);
        const float top=-24-19*lift+i*(7+4*lift), y=i*3.f;
        p.shape({{0,y},{reach*.49f,top*.43f+y*.56f},{reach,top},{reach-6,top+9},
                 {reach*.53f,top*.27f+3+y},{4,6+y}},enamel,wood,.9f);
        p.shape({{3,y+1},{reach*.52f,top*.44f+2+y*.5f},{reach-3,top+3},{reach*.59f,top*.23f+y},{9,3+y}},pearl);
        p.stroke({{6,y+3},{reach*.62f,top*.23f+y},{reach-3,top+4}},gilt,1.2f);
    }
}
void feathers(Pen p)
{
    for (int i=0; i<3; ++i)
    {
        const float dx=77.f-6*i, dy=-55.f+11*i;
        p.stroke({{5,-2},{dx*.57f,dy*.37f},{dx,dy},{dx-5,dy+10}},Color4F(1,.74f,.28f,.20f),4);
        p.shape({{5,-2},{dx*.57f,dy*.37f},{dx,dy},{dx-5,dy+10},{dx*.65f,dy*.33f},{19,0}},pearl,gold,1);
        p.stroke({{dx*.51f,dy*.26f},{dx*.88f,dy*.75f},{dx-4,dy+5}},ice,1.45f);
    }
}
void gem(Pen p)
{
    p.shape({{-14,-2},{-8,-7},{0,-15},{8,-7},{14,-2},{8,6},{0,13},{-8,6}},gold,edge,1.35f);
    p.facet(0,-1,9.3f,12.5f);
    p.star(-3.4f,-5,1.7f);
}
// 箭的轴线沿 +x，适配 PlayerArcher 的在弦/飞行角度，锚点继续使用原碰撞点。
void arrow(Pen p, bool flight)
{
    const float head = flight ? 15.f : 23.f, tail = flight ? -24.f : -46.f;
    p.stroke({{tail,0},{head-3,0}},Color4F(1,.73f,.15f,.3f),6);
    p.stroke({{tail,0},{head-3,0}},wood,3.6f);
    p.stroke({{tail,0},{head-3,0}},pearl,1.8f);
    p.glow(head-3,0,13,sun,.34f);
    p.shape({{head+2,0},{head-13,-6},{head-10,0},{head-13,6}},gilt,edge,1);
    p.shape({{head-2,0},{head-9,-2},{head-11,0},{head-9,2}},ice,azure,.65f);
    for (float s : {-1.f,1.f})
        p.shape({{tail+15,0},{tail+10,4*s},{tail+2,5*s},{tail+5,0}},pearl,wood,.8f);
    if (flight)
    {
        p.stroke({{tail,0},{tail-17,0}},sun,1.35f);
        p.star(tail-5,4,2);
        p.star(tail-10,-4,1.5f);
    }
    else p.star(head+4,0,2.1f);
}

void gear(Pen p)
{
    std::vector<Vec2> teeth;
    for (int i=0; i<10; ++i)
        for (Vec2 v : {Vec2(0,6.8f),Vec2(.1f,8.4f),Vec2(.59f,8.4f),Vec2(.68f,6.8f)})
        {
            const float angle=(i+v.x)*PI/5;
            teeth.emplace_back(std::cos(angle)*v.y,std::sin(angle)*v.y);
        }
    p.art->drawSolidPoly(teeth.data(),teeth.size(),bronze);
    p.art->drawPoly(teeth.data(),teeth.size(),true,iron,.9f);
    p.rim(0,0,5.7f,wood,1);
    p.stroke({{0,-5},{0,5}},wood,1);
    p.stroke({{-5,0},{5,0}},wood,1);
    p.disc(0,0,2.5f,iron);
    p.disc(0,0,1.7f,slate);
}
void base(Pen p)
{
    p.shape({{-34,35},{-26,28},{26,28},{34,35},{31,48},{-31,48}},iron,iron,1);
    p.shape({{-34,35},{-25,28},{25,28},{34,35},{23,37},{-23,37}},slate,metal,.8f);
    p.shape({{-29,46},{29,46},{31,48},{-31,48}},metal);
    p.stroke({{-22,38},{-11,38},{-6,43},{6,43},{11,38},{22,38}},bronze,2);
}
void winch(Pen p)
{
    p.shape({{24,34},{34,28},{48,29},{54,40},{49,48},{29,48}},iron,bronze,1);
    p.shape({{27,33},{34,30},{46,30},{50,36},{40,33},{32,36}},slate,metal,.7f);
    p.stroke({{30,44},{45,44},{49,41}},metal,3.4f);
    p.stroke({{31,44},{40,44}},bronze,1.2f);
    p.disc(40,37,9,metal);
    p.rim(40,37,9,iron,1.3f);
}
void drive(Pen p)
{
    p.shape({{48,35},{54,31},{66,31},{72,39},{73,46},{53,48},{48,43}},metal,iron,1.1f);
    p.shape({{49,40},{70,39},{72,44},{51,46}},iron);
    p.stroke({{50,34},{58,34},{64,33},{68,36}},bronze,2.6f);
    p.stroke({{61,33},{64,28},{67,28},{70,36}},iron,2.8f);
    p.stroke({{62,33},{64,29},{67,29},{69,35}},slate,1.2f);
    p.facet(65,29,3.2f,5.1f);
    p.disc(65.2f,42,2.6f,slate);
    p.disc(65.2f,42,.95f,gilt);
}

void halo(Pen p, bool outer)
{
    // 每一段保留缺口和星芒，接管期间内环与冠环分别旋转。
    const float r = outer ? 54 : 45;
    const int segments = outer ? 12 : 4;
    for (int i=0; i<segments; ++i)
    {
        const float angle=2*PI*i/segments;
        for (int k=0;k<2;++k)
        {
            const float extent=outer ? (k?.17f:.22f) : (k?.57f:.69f);
            const float radius = r+(k ? (outer?2:-2) : 0);
            Vec2 prev;
            for (int j=0;j<=20;++j)
            {
                const float a=angle+extent*(j*.1f-1);
                Vec2 v(std::cos(a)*radius,std::sin(a)*radius);
                if (j) p.stroke({prev,v}, k?gilt:wood, k?1.35f:.7f);
                prev=v;
            }
        }
    }
    if (outer)
    {
        for (float s : {-1.f,1.f})
        {
            p.shape({{-3,s*55},{0,s*65},{3,s*55},{0,s*52}},enamel,gold,.85f);
            p.shape({{s*55,-3},{s*65,0},{s*55,3},{s*52,0}},enamel,gold,.85f);
        }
        return;
    }
    for (int i=0;i<24;++i)
    {
        const float angle=i*PI/12;
        const Vec2 unit(std::cos(angle),std::sin(angle));
        p.stroke({unit*46,unit*(i%3?49:56)},gold,i%3?.72f:1.2f);
        if (!(i%3)) p.star(unit.x*56,unit.y*56,2.3f);
    }
}
void seal(Pen p)
{
    p.glow(0,0,46,azure,.72f);
    p.rim(0,0,42,ice,2.7f);
    p.rim(0,0,36,gilt,1.25f);
    for (int i=0;i<12;++i)
    {
        const Vec2 d(std::cos(i*PI/6),std::sin(i*PI/6));
        p.stroke({d*40,d*(i%3?36:30)},enamel,i%3?1.2f:2.4f);
    }
}

void component(Pen p, int part)
{
    auto rod=[&](Vec2 a,Vec2 b,float w)
    {
        p.stroke({a,b},iron,w+3);
        p.stroke({a,b},gold,w);
        p.stroke({a+Vec2(-.6f,-.6f),b+Vec2(-.6f,-.6f)},gilt,w*.38f);
    };
    auto hub=[&](float x,float y,float r)
    {
        p.disc(x,y,r,iron);
        p.rim(x,y,r-2,gold,2.5f);
        p.disc(x,y,r*.5f,metal);
        p.disc(x-1,y-1,r*.26f,pearl);
    };
    switch(part)
    {
    case oath::Ring:
        for(int i=0;i<8;++i)
        {
            const Vec2 d(std::cos(i*PI/4),std::sin(i*PI/4));
            rod(d*12,d*17,6);
        }
        hub(0,0,15);
        break;
    case oath::Motor:
        rod({-13,12},{10,-11},6);
        p.shape({{-7,-4},{5,-16},{17,-4},{5,8}},metal,iron,2);
        rod({-10,-4},{5,11},4);
        rod({1,-15},{16,0},4);
        hub(-11,11,8);
        break;
    case oath::Brake:
        hub(0,0,14);
        for(float s : {-1.f,1.f})
        {
            rod({s*9,-15},{s*17,-6},4);
            rod({s*17,-6},{s*17,6},4);
            rod({s*17,6},{s*9,15},4);
        }
        break;
    case oath::Winch:
        rod({-19,0},{19,0},4);
        for(int i=-2;i<=2;++i) rod({i*4.f-1,9},{i*4.f+1,-9},4);
        for(float s : {-1.f,1.f}) rod({s*13,-13},{s*13,13},5);
        break;
    case oath::Lens:
        rod({4,4},{15,15},6);
        hub(-5,-5,15);
        p.disc(-5,-5,10,azure);
        p.stroke({{-12,-6},{-10,-10},{-6,-12}},pearl,2.5f);
        break;
    case oath::Tracker:
        p.rim(0,0,14,iron,5); p.rim(0,0,14,sun,2);
        for(float s : {-1.f,1.f}) {rod({s*9,0},{s*19,0},2); rod({0,s*9},{0,s*19},2);}
        p.facet(0,0,6,8);
        break;
    case oath::Range:
        rod({-12,15},{0,-13},4); rod({12,15},{0,-13},4);
        rod({-13,6},{13,6},2.5f); hub(0,-12,8);
        break;
    case oath::Computer:
        for(float s : {-1.f,1.f}) rod({s*15,-14},{s*15,14},3);
        for(float y : {-11.f,0.f,11.f})
        {
            p.stroke({{-14,y},{14,y}},metal,3);
            hub(y*.66f,y,5); hub(y*.66f+(y>0?-10:10),y,5);
        }
        break;
    case oath::Stabilizer:
        rod({0,-17},{0,17},4); rod({-16,-5},{16,-5},3);
        for(float s : {-1.f,1.f}) { rod({s*14,-5},{s*14,7},2);hub(s*14,9,7); }
        p.facet(0,-5,6,8);
        break;
    case oath::Command:
        rod({-10,-17},{-10,17},4);
        p.shape({{-8,-14},{5,-17},{18,-13},{11,-5},{18,3},{6,1},{-8,5}},
                Color4F(.85f,.18f,.09f,1),edge,2);
        p.star(2,-6,5);
        break;
    case oath::Core:
        hub(0,0,18); p.facet(0,0,13,20); p.star(-4,-6,3);
        break;
    }
}
} // namespace

std::vector<IconSheet::Entry> sheetEntries()
{
    std::vector<IconSheet::Entry> entries;
    auto add = [&](std::string name,float x,float y,float halfX,float halfY,auto paint,float ref=1)
    {
        IconSheet::Entry entry;
        entry.frame=name;
        entry.halfX=halfX;
        entry.half=halfY;
        entry.page=IconSheet::PAGE_OATH;
        entry.bake=halfY >= 34 ? 2 : 3;
        entry.reference=ref;
        entry.pivot={-x,y};
        entry.draw=[=](DrawNode* n,const Color4F&){paint(Pen{n,{x,y}});};
        entries.push_back(entry);
    };
    for (int i=0;i<POSES;++i)
    {
        const float t=float(i)/(POSES-1);
        add(limb(i),41,12,45,24,[=](Pen p){bowLimb(p,17+10*t);});
        add(wing(i),30,-15,35,34,[=](Pen p){wingPlates(p,t);});
    }
    add(FEATHER,38,-26,44,34,feathers);
    add(GEM,0,0,17,18,gem);
    add(ARROW,-10,0,46,16,[](Pen p){arrow(p,false);});
    add(FLIGHT,-10,0,42,16,[](Pen p){arrow(p,true);});
    add(NIMBUS,0,0,61,61,[](Pen p){halo(p,false);});
    add(CROWN,0,0,74,74,[](Pen p){halo(p,true);});
    add(SEAL,0,0,50,50,seal);
    add(GLOW,0,0,74,74,[](Pen p){p.glow(0,0,70,sun,.8f);});
    add(STAR,0,0,12,18,[](Pen p){p.star(0,0,10);});
    add(WHEEL,0,0,10,10,gear);
    add(BASE,0,38,38,14,base);
    add(WINCH,39,38,19,14,winch);
    add(DRIVE,60,35,17,17,drive);
    for(int i=0;i<oath::PartCount;++i)
        add(part(i),0,0,24,24,[=](Pen p){component(p,i);},22);
    add(BELL,0,0,24,24,[](Pen p){
        p.disc(0,14,5,wood); p.disc(0,-15,5,edge);
        p.shape({{-17,11},{-12,2},{-10,-9},{-5,-14},{5,-14},{10,-9},{12,2},{17,11}},
                gold,edge,2);
        p.shape({{-9,5},{-7,-7},{-2,-12},{0,5}},gilt);
        p.stroke({{-15,8},{15,8}},enamel,2);p.facet(3,-3,5,8);
    },20);
    add(FAITH,0,0,24,24,[](Pen p){
        p.rim(0,0,14,wood,4);p.rim(0,0,14,gilt,2);
        p.star(0,0,13);p.facet(0,0,7,10);
    },21);
    add(LAMP,0,0,24,24,[](Pen p){
        p.shape({{-14,13},{-6,3},{-6,-5},{6,-5},{6,3},{14,13}},enamel,edge,2);
        p.stroke({{-16,14},{16,14}},gold,4);
        p.shape({{0,-5},{-6,-9},{0,-21},{6,-9}},sun,wood,1.4f);p.star(0,-11,3);
    },21);
    add(CART,0,0,24,24,[](Pen p){
        for(float x : {-8.f,0.f,8.f}) {p.disc(x,-8,7,wood); p.disc(x,-8,5,sun);}
        p.shape({{-18,-7},{14,-7},{11,7},{-13,7}},wood,iron,2);
        p.stroke({{-16,-5},{15,-5},{20,-12}},gilt,2);
        p.stroke({{-14,2},{12,2}},gold,2);
        for(float x : {-9.f,9.f}){p.disc(x,10,7,iron);p.disc(x,10,4,metal);}
    },21);
    return entries;
}
} // namespace oath_art

#include "Battle/BattleArt.h"
#include "Battle/MonsterBrush.h"
#include "Battle/MonsterParts.h"

using namespace ax;
using namespace monster_paint;

namespace BattleArt
{
namespace
{
void horn(const Brush& b)
{
    b.shape({{10, -13}, {16, -21}, {20, -29}, {20, -36}, {25, -30}, {27, -21}, {26, -14}, {21, -5}}, BRASS, 2.5f);
    b.shape({{12, -13}, {18, -22}, {21, -33}, {24, -24}, {19, -12}}, LIGHT);
    b.shape({{23, -22}, {25, -20}, {23, -12}, {18, -8}}, GOLD);
    b.stroke({{17, -17}, {24, -14}}, 0xc6652a, 1.6f);
}

void feet(const Brush& b)
{
    b.shape({{6, 14}, {17, 13}, {22, 16}, {24, 23}, {9, 23}}, 0x6e3142, 2.6f);
    b.shape({{12, 18}, {16, 22}, {11, 22}}, LIGHT);
    b.shape({{18, 18}, {22, 22}, {17, 22}}, GOLD);
}

void eye(const Brush& b, Pigment iris)
{
    b.shape({{2, -3}, {12, -6}, {21, -7}, {19, 2}, {15, 7}, {10, 9}, {5, 8}, {2, 5}}, 0x2e1830, 1.3f);
    b.shape({{4, -.5f}, {17, -4}, {15, 3}, {12, 5}, {8, 5}, {5, 3}}, iris);
    b.shape({{5, 0}, {15, -3}, {12, 2}, {9, 3}, {6, 2}}, SPARK);
}

void face(const Brush& b, Palette p, Pigment eyes = 0xff912c)
{
    b.gradient({0, 0}, {26.7f, 23.4f}, {INK, INK, INK});
    b.gradient({0, 0}, {24.6f, 21.2f}, p);
    b.shape({{-24, -3}, {-21, -11}, {-14, -16}, {-5, -19}, {-11, -13}, {-17, -10}}, p.glow);
    b.shape({{23, 3}, {20, 11}, {12, 17}, {4, 19}, {11, 13}, {18, 10}}, p.shade);
    b.shape({{-10, 12}, {-3, 10}, {3, 10}, {10, 12}, {5, 16}, {0, 17}, {-6, 15}}, INK);
    for (auto s : {b, b.reflected()})
    {
        eye(s, eyes);
        s.shape({{3, 11}, {8, 12}, {5, 15}}, SPARK);
    }
}

void littleImp(const Brush& b, Palette p = EMBER)
{
    for (auto s : {b, b.reflected()})
    {
        feet(s);
        horn(s);
        s.shape({{20, -7}, {33, -12}, {27, 1}, {20, 5}}, p.body, 2.5f);
    }
    face(b, p);
    b.shape({{-9, -19}, {0, -26}, {9, -19}, {0, -12}}, p.body, 2);
    b.shape({{-6, -19}, {0, -23}, {5, -20}, {-1, -18}}, p.glow);
    for (auto s : {b, b.reflected()})
        s.stroke({{3, -5}, {18, -10}}, p.glow, 1.65f);
}

void sprinter(const Brush& b)
{
    for (auto s : {b, b.reflected()})
    {
        feet(s);
        s.shape({{10, -11}, {20, -29}, {36, -35}, {26, -21}, {38, -23}, {24, -6}}, BRASS, 2.4f);
        s.shape({{16, -15}, {22, -27}, {32, -32}, {24, -20}}, LIGHT);
    }
    face(b, RUSH);
    for (auto s : {b, b.reflected()})
    {
        s.shape({{1, -10}, {14, -18}, {25, -19}, {32, -14}, {20, -12}, {22, -9}, {4, -5}}, 0x792434, 1.5f);
        s.shape({{5, -10}, {23, -17}, {16, -12}}, LIGHT);
        s.shape({{17, 9}, {26, 5}, {36, 3}, {28, 10}, {20, 13}}, GOLD, 2);
    }
    b.shape({{-4, -24}, {5, -24}, {0, -17}, {6, -17}, {-3, -7}, {-1, -14}, {-7, -14}}, LIGHT, 1.4f);
}

void bowArms(const Brush& b)
{
    b.stroke({{30, -28}, {39, -15}, {41, -4}, {38, 9}, {29, 21}}, INK, 6.3f);
    b.stroke({{30, -28}, {39, -15}, {41, -4}, {38, 9}, {29, 21}}, GOLD, 3.3f);
}

void bowArrow(const Brush& b)
{
    b.stroke({{21, -2}, {47, -2}}, INK, 5);
    b.stroke({{21, -2}, {47, -2}}, LIGHT, 2);
    b.shape({{45, -9}, {56, -2}, {45, 4}}, SILVER, 2);
}

void ranger(const Brush& b, bool equipped = true)
{
    littleImp(b, ARCHER);
    b.shape({{-25, -5}, {-21, -23}, {-5, -36}, {17, -31}, {24, -12}, {21, -9}, {0, -15}, {-15, -11}}, 0x552767, 2.6f);
    b.shape({{-22, -10}, {-18, -22}, {-5, -32}, {13, -29}, {-5, -25}}, 0xb673e9);
    b.stroke({{-22, -7}, {-12, -13}, {0, -17}, {21, -11}}, GOLD, 2);
    b.shape({{-6, -19}, {0, -26}, {6, -19}, {0, -11}}, 0x9ceaff, 2);
    if (!equipped) return;
    b.stroke({{30, -28}, {21, -3}, {29, 21}}, LIGHT, 1.7f);
    bowArms(b);
    bowArrow(b);
}

void ironMask(const Brush& b)
{
    b.shape({{-26, -6}, {-23, -17}, {-14, -25}, {0, -29}, {15, -24}, {23, -17}, {26, -6}, {12, -8}, {0, -2}, {-12, -8}},
            IRON, 2.5f);
    b.shape({{-24, -10}, {-19, -19}, {-9, -24}, {3, -26}, {-6, -19}, {-10, -11}}, STEEL);
    b.stroke({{-21, -16}, {-14, -22}, {-5, -25}}, SILVER, 2.2f);
    b.stroke({{-24, -7}, {-10, -9}, {0, -2}, {10, -9}, {24, -7}}, GOLD, 2.6f);
    b.shape({{-4, -27}, {4, -27}, {5, -10}, {0, 0}, {-5, -10}}, BRASS, 1.6f);
    b.shape({{-2, -27}, {2, -27}, {1, -9}, {-1, -6}}, LIGHT);
    b.shape({{-4, -13}, {0, -20}, {4, -13}, {0, -7}}, 0xef4938, 1.6f, GOLD);
}

void woodenShield(const Brush& b, bool cracked)
{
    // 厚金属包边、竖木板和四颗铆钉，盾顶压在眼睛下方，露出持斧的手。
    b.shape({{-14, 6}, {8, -2}, {34, 3}, {33, 18}, {25, 27}, {12, 32}, {-3, 28}, {-12, 20}}, BRASS, 3);
    b.shape({{-12, 7}, {8, 0}, {32, 4}, {30, 17}, {24, 24}, {12, 30}, {-2, 25}, {-10, 18}}, GOLD);
    b.shape({{-8, 9}, {9, 3}, {28, 7}, {27, 16}, {21, 22}, {12, 26}, {0, 22}, {-7, 17}}, 0x7e2925, 2);
    b.shape({{-6, 10}, {8, 5}, {10, 24}, {1, 20}, {-5, 17}}, 0xce5730);
    b.shape({{10, 5}, {26, 8}, {25, 12}, {11, 9}}, 0xac4224);
    b.stroke({{0, 9}, {2, 20}}, 0x632023, 1.7f);
    b.stroke({{18, 7}, {18, 20}}, 0x572035, 1.7f);
    b.stroke({{-11, 7}, {8, 0}, {31, 4}}, LIGHT, 2.2f);
    for (const auto p : {Vec2(-9, 9), Vec2(29, 7), Vec2(-3, 22), Vec2(24, 22)})
    {
        b.bead(p.x, p.y, 2.2f, INK);
        b.bead(p.x, p.y - .5f, 1.4f, LIGHT);
    }
    b.shape({{10, 3}, {14, 10}, {21, 13}, {15, 17}, {12, 24}, {8, 18}, {1, 15}, {7, 11}}, GOLD, 1.8f);
    b.shape({{10, 6}, {11, 14}, {4, 15}, {8, 12}}, LIGHT);
    b.bead(11, 14, 3.6f, BRASS);
    b.bead(10, 13, 2.4f, LIGHT);
    if (cracked)
    {
        b.stroke({{20, 2}, {14, 10}, {17, 14}, {8, 19}, {11, 22}, {6, 29}}, INK, 4);
        b.stroke({{15, 15}, {22, 16}, {26, 13}}, INK, 2.5f);
        b.stroke({{20, 4}, {15, 10}, {18, 14}, {10, 19}}, 0xffb857, 1.4f);
    }
}

void axeHead(const Brush& b)
{
    b.stroke({{-26, 16}, {-34, -29}}, INK, 5);
    b.stroke({{-26, 16}, {-34, -29}}, BRASS, 2.5f);
    b.shape({{-33, -25}, {-44, -32}, {-45, -21}, {-39, -12}, {-32, -18}, {-28, -16}, {-29, -28}}, STEEL, 2.4f);
    b.stroke({{-43, -29}, {-43, -21}, {-38, -14}}, SILVER, 2.7f);
}

void vanguard(const Brush& b, bool guarded, bool cracked, bool equipped = true)
{
    for (auto s : {b, b.reflected()})
    {
        feet(s);
        horn(s);
        s.shape({{16, 1}, {26, -5}, {33, 2}, {34, 12}, {25, 16}, {16, 10}}, STEEL, 2);
        s.stroke({{26, 0}, {30, 4}, {30, 8}}, SILVER, 2);
    }
    if (equipped) axeHead(b);
    face(b, EMBER);
    ironMask(b);
    if (guarded) woodenShield(b, cracked);
}

// 双手结印，悬浮的光幕由 MonsterView 独立驱动。
void sealPalm(const Brush& s, bool guarded)
{
    // 掌心朝上
    s.shape({{24, -4}, {24, -12}, {28, -9}, {32, -11}, {38, -15}, {37, -6}, {32, -2}}, 0x563969, 1.9f);
    s.stroke({{26, -8}, {31, -6}, {36, -10}}, 0xd7a4d8, 2);
    if (guarded)
    {
        s.shape({{28, -18}, {33, -25}, {37, -18}, {33, -11}}, 0x59ffff, 1.7f, 0x03507f);
        s.bead(33, -18, 2.3f, SPARK);
    }
}

void sealWeaver(const Brush& b, bool guarded, bool equipped = true)
{
    constexpr Palette midnight = {0x749dfa, 0x314a95, 0x1c244e};
    for (auto s : {b, b.reflected()})
    {
        feet(s);
        s.shape({{10, 13}, {25, -5}, {32, 7}, {30, 15}, {23, 21}, {8, 20}}, midnight.shade, 2);
        s.shape({{21, 4}, {32, -6}, {37, -6}, {34, 5}, {28, 13}}, midnight.body, 2);
        s.stroke({{23, 4}, {30, 8}}, SILVER, 2);
    }
    face(b, midnight, 0x48efff);
    b.shape({{-27, -5}, {-23, -20}, {-12, -30}, {0, -37}, {12, -30}, {23, -20}, {27, -5},
             {12, -10}, {0, -5}, {-12, -10}}, midnight.body, 2.8f);
    for (auto s : {b, b.reflected()})
    {
        s.shape({{5, -30}, {18, -21}, {12, -15}}, midnight.glow);
        s.shape({{14, -14}, {25, -22}, {31, -30}, {28, -16}, {23, -10}}, 0x87ddf7, 2);
        s.stroke({{0, -6}, {12, -11}, {24, -7}}, SILVER, 2);
        if (equipped) sealPalm(s, guarded);
    }
    b.shape({{0, -33}, {8, -19}, {0, -6}, {-8, -19}}, 0x23629a, 2, SILVER);
    b.shape({{0, -27}, {4, -19}, {0, -12}, {-4, -19}}, guarded ? 0x65ffff : 0x88a2be);
}

void fuse(const Brush& b)
{
    b.stroke({{0, -30}, {2, -38}, {10, -40}, {13, -46}}, INK, 6);
    b.stroke({{0, -30}, {2, -38}, {10, -40}, {13, -46}}, 0xe69a43, 2.7f);
}

void sparkFlame(const Brush& b)
{
    b.shape({{14, -57}, {18, -50}, {26, -51}, {21, -44}, {24, -36}, {15, -39}, {8, -35}, {8, -43}, {2, -48}, {11, -49}},
            0xff7624, 2);
    b.bead(14, -45, 5, LIGHT);
}

void bomber(const Brush& b, bool equipped = true)
{
    b.stroke({{-28, 10}, {-33, -12}, {-23, -23}}, GOLD, 5);
    for (auto s : {b, b.reflected()})
    {
        feet(s);
        horn(s);
    }
    face(b, COAL);
    b.shape({{-9, -19}, {-9, -29}, {8, -29}, {9, -19}}, GOLD, 2.2f);
    b.stroke({{-8, -23}, {8, -23}}, BRASS, 2.6f);
    if (equipped) fuse(b);
    if (equipped) sparkFlame(b);
    b.shape({{-13, 9}, {-6, 5}, {0, 9}, {6, 5}, {13, 9}, {10, 19}, {0, 24}, {-10, 19}}, 0xd54019, 2.4f);
    b.shape({{-8, 11}, {-2, 14}, {0, 9}, {6, 13}, {4, 18}, {-3, 19}}, 0xffef55);
    for (auto s : {b, b.reflected()})
        s.stroke({{25, -2}, {20, 3}, {22, 8}, {15, 12}}, 0xff8617, 2.8f);
}

void batWing(const Brush& s)
{
    s.shape({{15, -5},
             {30, -21},
             {35, -33},
             {38, -27},
             {49, -25},
             {54, -20},
             {57, -12},
             {51, -11},
             {47, -5},
             {45, 3},
             {37, 1},
             {30, 6},
             {27, 13},
             {18, 11}},
            0xb7314b, 2.8f);
    s.shape({{20, -1}, {35, -25}, {38, -21}, {49, -21}, {54, -15}, {43, -18}, {34, -15}}, 0xff8559);
    s.stroke({{34, -20}, {40, -13}, {45, -1}}, INK, 2.9f);
    s.stroke({{34, -20}, {29, -9}, {27, 8}}, INK, 2.9f);
    s.shape({{31, -24}, {35, -36}, {39, -25}}, LIGHT, 1.7f);
}

void bat(const Brush& b, bool equipped = true)
{
    for (auto s : {b, b.reflected()})
    {
        if (equipped) batWing(s);
        horn(s);
    }
    face(b, AIR);
    b.shape({{-8, -20}, {0, -26}, {8, -20}, {0, -13}}, 0xef644e, 1.9f);
    b.stroke({{-5, -20}, {0, -24}, {5, -20}}, LIGHT, 1.7f);
}

// 头顶十字属于治疗动作。减速、蓄力和精英标志仍独立于角色。
void healingCross(const Brush& b)
{
    b.shape({{-5, -43},
             {5, -43},
             {5, -35},
             {13, -35},
             {13, -25},
             {5, -25},
             {5, -17},
             {-5, -17},
             {-5, -25},
             {-13, -25},
             {-13, -35},
             {-5, -35}},
            SPARK, 2.9f, 0x184443);
}

void herbalist(const Brush& b, bool equipped = true)
{
    for (auto s : {b, b.reflected()})
    {
        s.shape({{1, 18}, {12, 7}, {29, 10}, {35, 18}, {21, 20}, {13, 24}}, 0x318055, 2.4f);
        s.stroke({{8, 17}, {24, 15}}, 0xc9e681, 2);
        s.shape({{11, -13}, {14, -27}, {29, -36}, {29, -24}, {23, -13}}, 0x469957, 2.2f);
        s.stroke({{16, -17}, {24, -29}}, 0xdef991, 2);
    }
    face(b, MOSS, 0x8dffdb);
    b.shape({{-24, -9}, {-19, -24}, {0, -28}, {19, -24}, {24, -9}, {3, -13}, {0, -10}, {-3, -13}}, 0x267b60, 2.2f);
    b.stroke({{-22, -10}, {0, -14}, {22, -10}}, GOLD, 2.4f);
    if (equipped) healingCross(b);
    b.bead(0, 17, 5, 0x22614b);
    b.bead(0, 16, 3.6f, LIGHT);
}

void splitter(const Brush& b)
{
    for (auto s : {b, b.reflected()})
    {
        feet(s);
        horn(s);
    }
    face(b, RIFT, 0xffb5ed);
    for (auto s : {b, b.reflected()})
    {
        s.shape({{17, -13}, {29, -18}, {26, -7}, {33, -4}, {24, 7}, {19, 10}, {23, -4}}, 0xc63073, 2);
        s.shape({{24, -10}, {28, -14}, {25, -6}}, 0xffb5ef);
        s.shape({{11, -29}, {7, -37}, {3, -29}, {8, -25}}, 0xff7ab9, 1.7f);
    }
    b.stroke({{-1, -23}, {-6, -10}, {1, -12}, {-2, 2}, {4, 5}, {-2, 21}}, 0x771643, 7);
    b.stroke({{-1, -23}, {-6, -10}, {1, -12}, {-2, 2}, {4, 5}, {-2, 21}}, 0xffecfd, 3.6f);
}

void armouredFist(const Brush& s)
{
    s.shape({{13, 9}, {24, 1}, {35, 6}, {36, 16}, {25, 23}, {14, 17}}, 0x8f192c, 2.6f);
    s.stroke({{27, 9}, {29, 16}}, GOLD, 2);
}

void berserker(const Brush& b, bool equipped = true)
{
    for (auto s : {b, b.reflected()})
    {
        feet(s);
        s.shape({{13, -10}, {18, -21}, {28, -18}, {35, -23}, {34, -36}, {42, -28}, {41, -14}, {34, -8}, {24, -3}},
                BRASS, 2.7f);
        s.shape({{29, -16}, {36, -22}, {36, -31}, {39, -25}, {36, -16}}, LIGHT);
        if (equipped) armouredFist(s);
    }
    face(b, RAGE);
    b.shape({{-14, -19}, {-16, -33}, {-9, -30}, {-2, -46}, {6, -35}, {16, -40}, {12, -20}, {1, -9}}, 0xee3f1d, 2.8f);
    b.shape({{-6, -23}, {-2, -37}, {4, -27}, {9, -32}, {2, -16}}, 0xffb82f);
    for (auto s : {b, b.reflected()})
    {
        s.shape({{0, -6}, {14, -16}, {28, -17}, {21, -8}, {6, -2}, {1, 0}}, 0x32162c);
        s.shape({{11, 12}, {17, 6}, {16, 16}, {10, 19}}, SPARK, 1.5f);
    }
}

void phantom(const Brush& b)
{
    // 无角、无鞋，隐身透明度交给怪物节点，状态标记与本体一起淡出。
    b.shape({{-22, -6},
             {-31, 8},
             {-20, 8},
             {-25, 19},
             {-13, 16},
             {-12, 24},
             {-1, 17},
             {9, 24},
             {14, 16},
             {25, 20},
             {21, 10},
             {31, 12},
             {24, -7}},
            0x80cedb, 2.6f, 0x273954);
    b.gradient({0, -4}, {24, 23}, MIST);
    b.shape({{-22, 5},
             {-25, -10},
             {-20, -22},
             {-9, -28},
             {0, -30},
             {14, -26},
             {23, -17},
             {25, -7},
             {22, 5},
             {16, -10},
             {0, -15},
             {-15, -11}},
            0xd6faff, 2, 0x34456a);
    b.shape({{-17, -19}, {-7, -26}, {6, -27}, {-1, -24}, {-10, -18}}, SPARK);
    b.gradient({0, 0}, {19, 13}, {0x3a7195, 0x24426b, 0x242442});
    for (auto s : {b, b.reflected()})
    {
        s.shape({{4, 0}, {8, -5}, {15, -5}, {13, 3}, {9, 6}, {5, 5}}, 0x74ffff);
        s.bead(9, 0, 2.6f, SPARK);
        s.shape({{27, -19}, {32, -29}, {37, -19}, {33, -14}}, 0xc2fdff, 2, 0x2e4670);
    }
}

void ritualStaff(const Brush& b)
{
    b.stroke({{30, 23}, {36, -21}}, INK, 7);
    b.stroke({{30, 23}, {36, -21}}, GOLD, 3.4f);
    b.shape(
        {{26, -35}, {29, -26}, {37, -22}, {46, -26}, {50, -35}, {51, -23}, {44, -17}, {35, -14}, {26, -21}, {23, -29}},
        GOLD, 2.2f);
    b.bead(38, -33, 9, INK);
    b.gradient({38, -33}, {7, 7}, {0xfff9ff, 0xea7cff, 0x8926c4});
    b.bead(36, -35, 2.8f, SPARK);
}

void caller(const Brush& b, bool equipped = true)
{
    b.shape({{-26, 23}, {-21, 7}, {19, 6}, {29, 23}, {10, 19}, {0, 24}, {-10, 19}}, 0x58256e, 2);
    face(b, SORCERY, 0xff6ad2);
    b.shape({{-30, -9},
             {-19, -25},
             {-12, -42},
             {3, -51},
             {26, -43},
             {14, -38},
             {11, -31},
             {22, -23},
             {29, -8},
             {18, -8},
             {0, -14},
             {-19, -7}},
            0x3d235a, 2.5f);
    b.shape({{-21, -17}, {-10, -38}, {2, -47}, {14, -44}, {2, -41}, {-6, -28}}, 0x8859cc);
    b.stroke({{-24, -12}, {-4, -18}, {9, -17}, {25, -10}}, GOLD, 2.4f);
    b.shape({{-6, -20}, {0, -31}, {6, -20}, {0, -10}}, 0xe17cf9, 1.9f, GOLD);
    if (equipped) ritualStaff(b);
}

void wardCircle(const Brush& b)
{
    b.rim(34, 7, 0x824829);
    b.rim(34, 4.8f, GOLD);
    b.rim(34, 1.9f, 0xfffee0);
}

void wardStones(const Brush& b)
{
    for (auto s : {b, b.reflected()})
        s.shape({{28, 0}, {34, -9}, {40, 0}, {34, 8}}, LIGHT, 1.8f, BRASS);
}

void pendant(const Brush& b)
{
    b.shape({{-10, 14}, {0, 8}, {10, 14}, {0, 24}}, 0x924429, 2);
    b.shape({{-5, 15}, {0, 11}, {5, 15}, {0, 20}}, LIGHT);
}

void wardBearer(const Brush& b, bool shielded, bool equipped = true)
{
    if (shielded) wardCircle(b);
    for (auto s : {b, b.reflected()})
    {
        feet(s);
        s.shape({{9, -15}, {17, -28}, {24, -32}, {23, -19}, {19, -12}}, LIGHT, 2);
    }
    face(b, AMBER);
    b.stroke({{-20, -12}, {0, -17}, {20, -12}}, 0x9e4220, 4);
    b.shape({{-7, -17}, {0, -29}, {7, -17}, {0, -8}}, 0x33c8cd, 2.3f);
    if (equipped) pendant(b);
    if (shielded) wardStones(b);
}

void heavyArm(const Brush& s)
{
    s.shape({{14, 5}, {28, -8}, {46, -3}, {41, 5}, {48, 12}, {32, 19}, {17, 13}}, IRON, 2.4f);
    s.stroke({{25, -3}, {31, -5}, {43, -2}, {39, 5}, {29, 8}}, GOLD, 2.3f);
    s.shape({{26, 11}, {34, 6}, {41, 10}, {33, 17}}, 0x823139, 1.9f, BRASS);
}

void overlord(const Brush& b, bool equipped = true)
{
    b.shape({{-15, -12},
             {-43, -13},
             {-37, 6},
             {-46, 23},
             {-21, 19},
             {-8, 24},
             {0, 18},
             {14, 24},
             {43, 21},
             {36, 4},
             {42, -13}},
            0x64173d, 2.5f);
    for (auto s : {b, b.reflected()})
    {
        feet(s);
        s.shape({{10, -10}, {13, -29}, {30, -22}, {39, -30}, {40, -42}, {48, -35}, {47, -19}, {39, -11}, {24, -3}},
                BRASS, 2.6f);
        s.shape({{26, -17}, {35, -21}, {42, -31}, {41, -38}, {45, -33}, {43, -22}, {34, -15}}, LIGHT);
        if (equipped) heavyArm(s);
    }
    face(b, ROYAL, 0xff691c);
    b.shape({{-20, 3}, {-10, 8}, {0, 10}, {10, 8}, {20, 3}, {17, 17}, {0, 24}, {-17, 17}}, IRON, 2);
    b.stroke({{-18, 7}, {-8, 12}, {0, 13}, {8, 12}, {18, 7}}, BRASS, 2.4f);
    for (auto s : {b, b.reflected()})
    {
        s.shape({{12, 13}, {18, 1}, {19, 12}, {12, 17}}, LIGHT, 1.7f);
        s.shape({{1, -3}, {10, -14}, {25, -15}, {20, -8}}, 0x270f2c);
    }
    b.shape({{-25, -13}, {-31, -42}, {-11, -29}, {0, -53}, {11, -29}, {31, -42}, {25, -13}, {0, -7}}, BRASS, 2.8f);
    b.shape({{-22, -16}, {-27, -36}, {-10, -24}, {0, -47}, {11, -23}, {27, -36}, {22, -16}, {0, -12}}, GOLD);
    b.shape({{-11, -18}, {0, -45}, {-3, -18}}, LIGHT);
    b.stroke({{-25, -15}, {0, -10}, {25, -15}}, LIGHT, 2.7f);
    b.shape({{-7, -19}, {0, -31}, {7, -19}, {0, -7}}, 0xc32742, 2.4f);
    b.shape({{-4, -20}, {0, -28}, {2, -21}}, 0xffb896);
    b.shape({{-4, 15}, {0, 11}, {4, 15}, {0, 21}}, GOLD);
}
}  // namespace

void drawMonster(DrawNode* art, MonsterType type, float r, bool shielded, bool cracked)
{
    const Brush pen{art, r / RADIUS};
    switch (type)
    {
    case MonsterType::Normal:
        littleImp(pen);
        break;
    case MonsterType::Fast:
        sprinter(pen);
        break;
    case MonsterType::Ranged:
        ranger(pen);
        break;
    case MonsterType::Shield:
        sealWeaver(pen, shielded);
        break;
    case MonsterType::Buckler:
        vanguard(pen, shielded, cracked);
        break;
    case MonsterType::Bomber:
        bomber(pen);
        break;
    case MonsterType::Flyer:
        bat(pen);
        break;
    case MonsterType::Healer:
        herbalist(pen);
        break;
    case MonsterType::Splitter:
        splitter(pen);
        break;
    case MonsterType::Rager:
        berserker(pen);
        break;
    case MonsterType::Ghost:
        phantom(pen);
        break;
    case MonsterType::Summoner:
        caller(pen);
        break;
    case MonsterType::Aegis:
        wardBearer(pen, shielded);
        break;
    case MonsterType::Boss:
        overlord(pen);
        break;
    case MonsterType::Count:
        break;
    }
}
std::vector<IconSheet::Entry> monsterParts()
{
    namespace key = monster_parts;
    std::vector<IconSheet::Entry> result;
    const Vec2 feet(0, RADIUS);
    // 与既有立绘共用笔触，去掉将由关节驱动的部分，避免抬手后留下第二把武器。
    const auto body = [&](const char* name, int halfX, int halfY, auto draw) {
        result.push_back(piece(name, halfX, halfY, {}, feet, draw));
    };
    body(key::archer, 38, 40, [](const Brush& b) { ranger(b, false); });
    body(key::guard, 38, 40, [](const Brush& b) { vanguard(b, false, false, false); });
    body(key::weaver, 41, 42, [](const Brush& b) { sealWeaver(b, true, false); });
    body(key::brokenWeaver, 41, 42, [](const Brush& b) { sealWeaver(b, false, false); });
    body(key::powder, 40, 40, [](const Brush& b) { bomber(b, false); });
    body(key::bat, 32, 40, [](const Brush& b) { bat(b, false); });
    body(key::medic, 40, 41, [](const Brush& b) { herbalist(b, false); });
    body(key::giant, 46, 51, [](const Brush& b) { berserker(b, false); });
    body(key::mage, 35, 56, [](const Brush& b) { caller(b, false); });
    body(key::lord, 53, 58, [](const Brush& b) { overlord(b, false); });

    result.push_back(piece(key::bow, 18, 34, {35,-3}, {40,-2}, bowArms));
    result.push_back(piece(key::shaft, 26, 11, {38,-2}, {21,-2}, bowArrow));
    result.push_back(piece(key::axe, 16, 30, {-35,-8}, {-28,6}, axeHead));
    result.push_back(piece(key::buckler, 30, 23, {10,15}, {12,13}, [](const Brush& b) { woodenShield(b, false); }));
    result.push_back(piece(key::cracked, 30, 23, {10,15}, {12,13}, [](const Brush& b) { woodenShield(b, true); }));
    result.push_back(piece(key::palm, 12, 16, {31,-13}, {28,-6}, [](const Brush& b) { sealPalm(b, true); }));
    result.push_back(piece(key::unsealed, 12, 16, {31,-13}, {28,-6}, [](const Brush& b) { sealPalm(b, false); }));
    result.push_back(piece(key::wick, 14, 16, {6,-38}, {0,-30}, fuse));
    result.push_back(piece(key::flame, 16, 16, {14,-46}, {14,-45}, sparkFlame));
    result.push_back(piece(key::wing, 27, 30, {36,-11}, {19,0}, batWing));
    result.push_back(piece(key::cross, 18, 18, {0,-30}, {0,-30}, healingCross));
    result.push_back(piece(key::fist, 17, 16, {25,12}, {20,11}, armouredFist));
    result.push_back(piece(key::staff, 18, 39, {37,-9}, {32,7}, ritualStaff));
    result.push_back(piece(key::pauldron, 22, 19, {31,6}, {20,7}, heavyArm));
    body(key::bearer, 34, 41, [](const Brush& b) { wardBearer(b, false, false); });
    result.push_back(piece(key::pendant, 15, 15, {0,16}, {0,16}, pendant));
    result.push_back(piece(key::ward, 46, 43, {}, {}, [](const Brush& b) { wardCircle(b); wardStones(b); }));
    appendStrikeArt(result);
    return result;
}
}  // namespace BattleArt

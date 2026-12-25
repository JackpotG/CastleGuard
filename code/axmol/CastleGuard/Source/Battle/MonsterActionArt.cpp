#include "Battle/MonsterBrush.h"
#include "Battle/MonsterParts.h"

namespace monster_paint
{
namespace
{
// 爪和臂甲以腕为原点，向下为出手方向。左右手共用同一张图。
void talon(const Brush& b)
{
    b.shape({{-7,2}, {-7,-4}, {1,-7}, {9,-4}, {13,5}, {10,12}, {-3,13}}, EMBER.body, 2.4f);
    b.shape({{-4,-3}, {2,-5}, {8,-2}, {3,1}, {-5,1}}, EMBER.glow);
    for (int i = 0; i < 3; ++i)
    {
        const float x = -5 + 6 * i, y = 6 + (i == 1 ? 3.f : 0.f);
        b.shape({{x,y+1}, {x+4,y-1}, {x+5,y+5}, {x+1,y+11}, {x,y+5}}, GOLD, 1.55f);
        b.stroke({{x+1,y+2},{x+1,y+5}}, SPARK, 1.5f);
    }
}

void scythe(const Brush& b)
{
    b.shape({{-6,2}, {0,-6}, {7,-4}, {14,6}, {12,16}, {2,28}, {4,12}, {-4,9}}, BRASS, 2.1f);
    b.shape({{2,0}, {9,4}, {12,12}, {5,23}, {7,11}}, GOLD);
    b.stroke({{10,7}, {11,13}, {6,21}}, LIGHT, 2);
    b.shape({{-5,5}, {0,-3}, {5,5}, {1,10}}, RUSH.body, 1.4f);
}

void wisp(const Brush& b)
{
    b.shape({{-5,5}, {-3,-3}, {7,-12}, {6,-2}, {15,-6}, {9,6}, {13,11}, {6,20}, {5,14},
             {0,25}, {-3,14}, {-9,20}, {-6,9}}, 0x57a7d9, 1.8f, 0x29365c);
    b.shape({{-3,7}, {4,-4}, {3,4}, {9,1}, {4,12}, {0,21}, {1,10}, {-6,15}}, 0xc6ffff);
    b.bead(1, 5, 3, SPARK);
}

void pincer(const Brush& b)
{
    b.shape({{-5,2}, {1,-6}, {10,-4}, {15,7}, {10,17}, {-2,23}, {4,9}, {-7,7}}, RIFT.shade, 2);
    b.shape({{-2,1}, {6,-3}, {12,7}, {7,15}, {1,19}, {6,9}}, RIFT.body);
    b.stroke({{7,0}, {11,6}, {7,13}}, RIFT.glow, 2);
    b.bead(3,2,2,0xffebff);
}

void gauntlet(const Brush& b)
{
    b.shape({{-10,-6}, {9,-6}, {15,3}, {14,13}, {7,18}, {-8,18}, {-15,12}, {-14,3}}, IRON, 2.8f);
    b.shape({{-12,1}, {-8,-5}, {8,-5}, {13,2}, {4,6}, {-4,6}}, STEEL);
    b.stroke({{-12,1}, {0,6}, {12,1}}, GOLD, 2.6f);
    for (int i = -1; i <= 1; ++i)
    {
        const float x = i * 8.f;
        b.shape({{x-3,9}, {x+3,8}, {x+3,14}, {x,22}, {x-3,15}}, GOLD, 1.7f);
        b.stroke({{x,10}, {x,15}}, LIGHT, 1.8f);
    }
    b.shape({{-5,1},{0,-5},{5,1},{0,9}}, 0xfb4f36, 1.6f, INK);
    b.bead(0,1,2.4f,SPARK);
}

void leaf(const Brush& b)
{
    b.shape({{-5,3}, {-9,-7}, {-6,-14}, {3,-24}, {11,-29}, {9,-11}, {4,-2}}, MOSS.body, 2, 0x204244);
    b.shape({{-5,-3}, {-6,-11}, {7,-24}, {2,-12}}, MOSS.glow);
    b.stroke({{-3,1}, {0,-11}, {6,-20}}, 0xfff4a6, 1.8f);
    b.bead(-3,0,4,0x205541);
    b.bead(-3,-1,2.5f,GOLD);
}

// 透明羽化的发光面与数种可染色的掠光。无运行时顶点绘制。
void glow(const Brush& b)
{
    constexpr int sides = 40;
    const Color4F white(1,1,1,1), clear(0,0,0,0);
    const auto point = [&b](float a) { return b.at({24 * std::cos(a), 24 * std::sin(a)}); };
    for (int i = 0; i < sides; ++i)
    {
        const Vec2 pts[] = {b.at({0,0}), point(TURN*i/sides), point(TURN*(i+1)/sides)};
        const Color4F tones[] = {white,clear,clear};
        b.node->drawColoredTriangle(pts,tones);
    }
}

void slash(const Brush& b)
{
    b.shape({{-31,-18}, {-21,-2}, {-12,5}, {-1,10}, {12,13}, {30,11}, {12,19}, {-2,18},
             {-13,14}, {-23,4}}, 0xffffff);
    b.shape({{-26,6}, {-14,16}, {1,22}, {-11,21}}, 0xffffff);
}

void rune(const Brush& b)
{
    b.rim(18,1.3f,0xffffff);
    b.rim(22,1.2f,0xffffff);
    for (auto s : {b,b.reflected()})
    {
        s.shape({{0,-20},{4,-13},{0,-7},{-4,-13}},0xffffff);
        s.stroke({{0,16},{13,-7},{0,-7}},0xffffff,1.4f);
        s.shape({{13,0},{19,-4},{24,0},{19,4}},0xffffff);
        s.bead(10,8,2,0xffffff);
    }
}

void ember(const Brush& b)
{
    b.shape({{-12,-2}, {-8,-13}, {-4,-7}, {0,-20}, {6,-6}, {10,-10}, {12,1}, {8,9}, {0,14}, {-9,9}},
            0xb42a48, 1.8f, 0x5f193a);
    b.gradient({0,1}, {11,11}, {0xffea71,0xff982d,0xe33723});
    b.shape({{0,-9},{6,1},{0,9},{-6,1}}, 0xffef95);
    b.bead(0,1,3.8f,0xfffef6);
}
}  // namespace

void appendStrikeArt(std::vector<IconSheet::Entry>& parts)
{
    namespace k = monster_parts;
    const auto add = [&](const char* id, float w, float h, auto draw, bool tinted = false) {
        auto entry = piece(id, w, h, {}, {}, draw);
        entry.tinted = tinted;
        parts.push_back(std::move(entry));
    };
    add(k::talon, 16, 24, talon);
    add(k::scythe, 18, 32, scythe);
    add(k::wisp, 19, 29, wisp);
    add(k::pincer, 19, 27, pincer);
    add(k::gauntlet, 20, 26, gauntlet);
    add(k::leaf, 15, 33, leaf);
    add(k::ribbon, 34, 25, slash, true);
    add(k::light, 27, 27, glow, true);
    add(k::sigil, 27, 27, rune, true);
    add(k::orb, 16, 24, ember);
    add(k::thread, 20, 4, [](const Brush& b) { b.stroke({{-16,0},{16,0}}, LIGHT, 1.7f); });
    add(k::spark, 15, 19, [](const Brush& b) {
        b.shape({{0,-16},{2,-3},{12,0},{2,3},{0,16},{-2,3},{-12,0},{-2,-3}},0xffffff);
    }, true);
    add(k::ray, 8, 26, [](const Brush& b) {
        b.shape({{0,-24},{4,12},{0,23},{-4,12}},0xffffff);
    }, true);
    add(k::streak, 16, 28, [](const Brush& b) {
        b.shape({{-11,-21},{-5,14},{-9,21}},0xffffff);
        b.shape({{0,-26},{3,19},{0,25},{-2,19}},0xffffff);
        b.shape({{12,-16},{11,22},{8,16}},0xffffff);
    }, true);
}
}  // namespace monster_paint

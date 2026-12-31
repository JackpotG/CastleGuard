#pragma once

#include "Campaign/StarRating.h"
#include "UI/StarBadge.h"
#include "UI/StarReveal.h"
#include "axmol.h"

#include <array>
#include <vector>

// 一行评级星：星、星名和条件短语。结算页用它展示本局结果，以后的章节页可以只读复用。
// 它只读 starSlots() 算好的结果：拿到了几颗、哪些是新得，不判定也不入账。
// 动画只演本局新得的星，其余是静态终态，见 StarReveal 与 docs/30 第 5.3 节。
class StarRowView : public ax::Node
{
public:
    CREATE_FUNC(StarRowView);
    static constexpr float RADIUS = 34.f;
    // 星加两行文字占的高度，供面板预留。
    static constexpr float HEIGHT = 140.f;

    bool init() override;
    // animate 为假时直接是终态，用于从战报等处再次打开。
    void show(const std::vector<StarSlot>& slots, bool animate);
    void clear();
    bool empty() const { return _slots.empty(); }
    // 相邻两颗星的中心间距。星按这一间距居中排开。
    void setSpacing(float spacing);
    // 每帧推进。落位的星通过界面音效提示。
    void update(float dt);
    // 跳到终态，返回此前是否还在演。
    bool finish();
    bool animating() const { return !empty() && !_timeline.done(); }

private:
    struct Cell
    {
        StarBadge* badge = nullptr;
        ax::Label* name = nullptr;
        ax::Label* hint = nullptr;
    };
    void place();
    void render();

    std::array<Cell, STAR_COUNT> _cells;
    std::vector<StarSlot> _slots;
    star_reveal::Timeline _timeline;
    float _spacing = 160.f;
};

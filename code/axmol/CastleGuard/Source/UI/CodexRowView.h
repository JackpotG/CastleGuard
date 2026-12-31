#pragma once

#include "Campaign/CollectionModel.h"
#include "axmol.h"

#include <vector>

// 结算页里“本局新遇见、新收录”的怪物小画像一行，失败局只有新遇见。
// 只读结算已经提交的 CodexUpdate，不判定收录，也不发奖：首次收录奖励（默认 0，奖励大于 0 才显示）早已入账。
class CodexRowView : public ax::Node
{
public:
    CREATE_FUNC(CodexRowView);
    static constexpr float CHIP_WIDTH = 94.f;
    static constexpr float CHIP_HEIGHT = 96.f;
    static constexpr float REWARD_HEIGHT = 34.f;
    static constexpr size_t MAX_CHIPS = 5;

    void show(const CodexUpdate& update);
    void clear();
    bool empty() const { return _count == 0; }
    // 这一行占的高度，没有内容时为 0，供面板预留。
    float height() const;

private:
    size_t _count = 0;
    bool _reward = false;
};

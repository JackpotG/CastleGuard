#pragma once

#include "Campaign/GuideProgress.h"
#include "axmol.h"

// 目标与真实控件共用坐标。已达成只由界面的实际状态或已执行的玩法事件报告。
struct GuideSpot
{
    ax::Rect area;
    bool reached = false;
    static GuideSpot done() { return {{}, true}; }
    static GuideSpot local(ax::Node* node, ax::Rect rect)
    {
        const auto low = node->convertToWorldSpace(rect.origin);
        const auto high = node->convertToWorldSpace(rect.origin + rect.size);
        return {{low, high - low}};
    }
    static GuideSpot control(ax::Node* node)
    {
        return local(node, {ax::Vec2::ZERO, node->getContentSize()});
    }
};

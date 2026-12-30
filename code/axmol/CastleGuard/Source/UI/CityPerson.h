#pragma once

#include "axmol.h"

// 门前出迎与街上行走共用同一套脚底、肩、颈和手持物。人物本身不持有路径或仪式时钟。
class CityPerson
{
public:
    enum class Role { Neighbor, Greeter, Child, Keeper, Reader, Smith, Standard, Sentinel, Carrier, Lamplighter };
    void init(ax::Node* parent, Role job, int order, float scale, float phase);
    void pose(ax::Vec2 foot, float facing, float time, float stride, float bow, float opacity, float turn = 0);
    void tint(ax::Color3B color);
    void sortAtFoot();
    ax::Vec2 lanternCenter(ax::Node* district) const;

private:
    void carry(float time, float bow, float stride, float hand);
    Role role{};
    float delay = 0;
    ax::Node *root = nullptr, *body = nullptr;
    ax::Sprite *head = nullptr, *arm = nullptr, *left = nullptr, *right = nullptr, *item = nullptr;
    int flagFrame = -1;
};

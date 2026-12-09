#pragma once

#include "Battle/CastleDefenseModel.h"
#include "axmol.h"

class CastleDefenseView
{
public:
    void init(ax::Node* root);
    void layout(const ax::Rect& field, const ax::Vec2& wall, bool oblique);
    void refresh(const CastleDefenseModel& model);
    void clear();
    SpellPoint towerPosition(int index) const;
private:
    ax::DrawNode* _facilities = nullptr;
    ax::DrawNode* _bolts = nullptr;
    ax::Rect _field;
    ax::Vec2 _wall;
    bool _oblique = true;
    CastleDefenseStats _drawn;
    bool _dirty = true;
};

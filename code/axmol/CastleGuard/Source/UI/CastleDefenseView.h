#pragma once

#include "Battle/CastleDefenseModel.h"
#include "axmol.h"

class CastleDefenseView
{
public:
    void init(ax::Node* worldRoot, ax::Node* battleRoot);
    void layout(const ax::Rect& field, const ax::Vec2& wall, bool oblique);
    void setFacilities(int towers, float lavaWidth);
    void drawProjectiles(const std::vector<MagicBolt>& bolts);
    void clearProjectiles();
    SpellPoint towerMuzzle(int index) const;
private:
    void drawFacilities();
    ax::Vec2 towerBase(int index) const;
    float towerScale() const;
    ax::DrawNode* _towers = nullptr;
    ax::DrawNode* _lava = nullptr;
    ax::DrawNode* _bolts = nullptr;
    ax::Rect _field;
    ax::Vec2 _wall;
    bool _oblique = true;
    int _towerCount = 0;
    float _lavaWidth = 0;
};

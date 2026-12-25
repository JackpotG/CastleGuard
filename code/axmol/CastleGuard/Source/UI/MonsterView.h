#pragma once

#include "UI/MonsterMotion.h"
#include "axmol.h"

class IconView;

// 手记与战场共用的怪物立绘。地面投影和悬浮光幕独立于命中半径。
class MonsterView final : public ax::Node
{
public:
    CREATE_FUNC(MonsterView);
    void show(MonsterType type, float radius, bool guarded, bool cracked = false, bool inField = false);
    void pose(const AttackCue& cue, ax::Vec2 target, float phase);
    void animateVeil(float phase);

private:
    void apply(const MonsterPose& pose);
    std::string _portrait;
    bool _guarded = false, _cracked = false;
    ax::Node* _rig = nullptr;
    IconView* _body = nullptr;
    std::array<IconView*, MonsterPose::capacity> _joints{};
    size_t _visible = 0;
    ax::Sprite* _shadow = nullptr;
    ax::Node* _aura = nullptr;
    ax::Sprite* _veil = nullptr;
    ax::Sprite* _rune = nullptr;
};

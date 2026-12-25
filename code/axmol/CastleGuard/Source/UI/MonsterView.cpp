#include "UI/MonsterView.h"

#include "Battle/BattleFrames.h"
#include "UI/IconView.h"
#include "UI/KingdomArt.h"

#include <cmath>

using namespace ax;

void MonsterView::show(MonsterType type, float radius, bool guarded, bool cracked, bool inField)
{
    if (!_body)
    {
        setCascadeOpacityEnabled(true);
        setCascadeColorEnabled(true);
        _rig = Node::create();
        _rig->setCascadeOpacityEnabled(true);
        _rig->setCascadeColorEnabled(true);
        addChild(_rig);
        _body = IconView::create();
        _body->setPosition(0, -25);
        _rig->addChild(_body);
    }
    setVisible(true);
    _guarded = guarded;
    _cracked = cracked;
    _portrait = cracked ? BattleFrames::BUCKLER_CRACKED : BattleFrames::monster(type, guarded);
    _rig->setPosition(0, radius);
    _rig->setScale(radius / 25.f);
    apply({});
    if (inField)
    {
        if (!_shadow) _shadow = KingdomArt::place(this, "enemy-shadow", 0, 0, -2);
        const bool floats = type == MonsterType::Flyer || type == MonsterType::Ghost;
        _shadow->setPositionY(floats ? -radius * .58f : -1);
        _shadow->setOpacity(floats ? 143 : 232);
        _shadow->setScale((floats ? .72f : 1) * radius / 25);
    }
    if (_shadow) _shadow->setVisible(inField);
    const bool magic = type == MonsterType::Shield && guarded;
    if (magic)
    {
        if (!_aura)
        {
            _aura = Node::create();
            _aura->setCascadeOpacityEnabled(true);
            addChild(_aura, 1);
            _veil = KingdomArt::place(_aura, "veil");
            _rune = KingdomArt::place(_aura, "veil-rune", 0, 0, 1);
        }
        _aura->setScale(radius / 25);
        animateVeil(0);
    }
    if (_aura) _aura->setVisible(magic);
}

void MonsterView::pose(const AttackCue& cue, Vec2 target, float phase)
{
    apply(MonsterPose::sample(cue, _guarded, _cracked, target.x, -target.y, phase));
}

void MonsterView::apply(const MonsterPose& pose)
{
    const char* frame = pose.torso ? pose.torso : _portrait.c_str();
    if (_body->frame() != frame) _body->show(frame, 25);
    _body->setPosition(pose.x, -25 - pose.y);
    _body->setRotation(pose.angle);
    _body->setScale(pose.sx, pose.sy);
    // 仅在该槽位第一次需要更多关节时扩充。换怪及破盾后主动隐藏剩余图层。
    for (size_t i = 0; i < pose.count; ++i)
    {
        const auto& layer = pose.layers[i];
        auto*& joint = _joints[i];
        if (!joint)
        {
            joint = IconView::create();
            _rig->addChild(joint, layer.depth);
        }
        if (joint->frame() != layer.frame) joint->show(layer.frame);
        joint->setVisible(true);
        if (joint->getLocalZOrder() != layer.depth) joint->setLocalZOrder(layer.depth);
        joint->setPosition(layer.x, -layer.y);
        joint->setRotation(layer.angle);
        joint->setScale(layer.sx, layer.sy);
        const Color3B color((layer.tint >> 16) & 255, (layer.tint >> 8) & 255, layer.tint & 255);
        if (joint->getColor() != color) joint->setColor(color);
        const auto opacity = static_cast<uint8_t>(layer.opacity * 255 + .5f);
        if (joint->getOpacity() != opacity) joint->setOpacity(opacity);
    }
    for (size_t i = pose.count; i < _visible; ++i) _joints[i]->setVisible(false);
    _visible = pose.count;
}

void MonsterView::animateVeil(float phase)
{
    if (!_aura) return;
    // 从双掌逸出的光流伸缩，咒印独立上浮。变换围绕身体中心，不带动角色或判定。
    _veil->setPositionY(25 + 1.6f * std::sin(phase));
    _veil->setScale(.25f * (1 + .045f * std::sin(phase)), .25f * (1 + .07f * std::cos(phase)));
    _veil->setOpacity(static_cast<uint8_t>(221 + 30 * std::cos(phase)));
    _rune->setPositionY(25 + 2.5f * std::sin(phase + .65f));
    _rune->setRotation(4 * std::sin(phase * .72f));
    _rune->setOpacity(static_cast<uint8_t>(219 + 35 * std::sin(phase * 2)));
}

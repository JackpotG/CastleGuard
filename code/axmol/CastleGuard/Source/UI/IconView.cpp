#include "UI/IconView.h"

#include "UI/IconSheet.h"
#include "UI/HudFrames.h"

using namespace ax;

IconView* IconView::create()
{
    auto* view = new IconView();
    if (view->init())
    {
        view->autorelease();
        return view;
    }
    delete view;
    return nullptr;
}

bool IconView::init()
{
    if (!Node::init()) return false;
    // 整体淡出、整体着色（例如怪物隐身、特效渐隐）直接作用在这个节点上，由它传给精灵。
    setCascadeOpacityEnabled(true);
    setCascadeColorEnabled(true);
    _spriteParent = this;
    return true;
}

IconView* IconView::createCircular(float radius)
{
    auto* view = create();
    auto* frame = IconSheet::loadFrame(HudFrames::DISC);
    if (!frame)
    {
        view->_spriteParent = nullptr;
        return view;
    }
    const auto* entry = IconSheet::find(HudFrames::DISC);
    auto* stencil = Sprite::createWithSpriteFrame(frame);
    stencil->setScale(radius / (entry->reference * IconSheet::bakeScale(*entry)));
    auto* clip = ClippingNode::create(stencil);
    clip->setAlphaThreshold(0.5f);
    clip->setCascadeOpacityEnabled(true);
    clip->setCascadeColorEnabled(true);
    view->addChild(clip);
    view->_spriteParent = clip;
    return view;
}

void IconView::show(const std::string& frame, float radius, const Color4F& tint)
{
    setVisible(true);
    if (frame == _frame && radius == _radius && tint == _tint) return;

    const auto* entry = IconSheet::find(frame);
    _frame.clear();
    if (_sprite) _sprite->setVisible(false);
    if (!entry)
    {
        AXLOGE("[IconSheet] unknown icon frame '{}'", frame);
        return;
    }
    if (!_spriteParent) return;

    auto* spriteFrame = IconSheet::loadFrame(*entry);
    if (!spriteFrame) return;
    const float scale = (radius > 0.0f ? radius : entry->reference) / entry->reference;
    const float bake = IconSheet::bakeScale(*entry);
    if (_sprite)
        _sprite->setSpriteFrame(spriteFrame);
    else
    {
        _sprite = Sprite::createWithSpriteFrame(spriteFrame);
        _spriteParent->addChild(_sprite);
    }
    // 锚点 = 枢轴点在整格里的相对位置，缩放和旋转都围绕它，枢轴点始终落在本节点原点。
    const float cellW = static_cast<float>(IconSheet::cellWidth(*entry));
    const float cellH = static_cast<float>(IconSheet::cellHeight(*entry));
    _sprite->setAnchorPoint(Vec2(0.5f + entry->pivot.x * bake / cellW, 0.5f + entry->pivot.y * bake / cellH));
    _sprite->setScale(scale / bake);
    const auto rgb = entry->tinted ? tint : Color4F::WHITE;
    _sprite->setColor(Color3B(static_cast<uint8_t>(rgb.r * 255.0f + 0.5f),
                              static_cast<uint8_t>(rgb.g * 255.0f + 0.5f),
                              static_cast<uint8_t>(rgb.b * 255.0f + 0.5f)));
    _sprite->setOpacity(static_cast<uint8_t>(tint.a * 255.0f + 0.5f));
    _sprite->setVisible(true);
    _frame = frame;
    _radius = radius;
    _tint = tint;
}

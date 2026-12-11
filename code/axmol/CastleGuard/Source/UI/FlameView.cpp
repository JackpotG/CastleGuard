#include "UI/FlameView.h"

#include "Scene/WallFacilityArt.h"
#include "UI/IconView.h"

#include <cstdlib>

using namespace ax;

FlameView* FlameView::create(const char* frame)
{
    auto* view = new FlameView();
    if (view->init(frame ? frame : wall_facility_art::FRAME_FLAME))
    {
        view->autorelease();
        return view;
    }
    delete view;
    return nullptr;
}

bool FlameView::init(const char* frame)
{
    if (!Node::init()) return false;
    _flame = IconView::create();
    _flame->show(frame);
    addChild(_flame);

    // 摇曳：高度忽高忽低、宽度反向变化，亮度轻微起伏；每簇火的起始时间随机错开，不会整齐划一。
    const float stagger = static_cast<float>(std::rand() % 100) / 100.0f * 0.4f;
    auto* flame = _flame;
    _flame->runAction(Sequence::create(DelayTime::create(stagger), CallFunc::create([flame] {
        auto* sway = Sequence::create(Spawn::create(ScaleTo::create(0.17f, 0.94f, 1.10f), FadeTo::create(0.17f, 255), nullptr),
                                      Spawn::create(ScaleTo::create(0.21f, 1.05f, 0.92f), FadeTo::create(0.21f, 225), nullptr),
                                      Spawn::create(ScaleTo::create(0.14f, 0.98f, 1.04f), FadeTo::create(0.14f, 245), nullptr),
                                      nullptr);
        flame->runAction(RepeatForever::create(sway));
    }), nullptr));
    return true;
}

void FlameView::setFlameScale(float scale)
{
    setScale(scale);
}

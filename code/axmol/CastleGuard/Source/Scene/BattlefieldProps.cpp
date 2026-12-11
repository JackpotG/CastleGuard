#include "Scene/BattlefieldProps.h"

#include "Scene/BattlefieldArt.h"
#include "UI/IconView.h"

using namespace ax;

BattlefieldProps* BattlefieldProps::create()
{
    auto* props = new BattlefieldProps();
    if (props->init())
    {
        props->autorelease();
        return props;
    }
    delete props;
    return nullptr;
}

void BattlefieldProps::layout(const Vec2& origin, const Size& visibleSize, float wallTop)
{
    removeAllChildren();
    for (const auto& prop : battlefield_art::props(origin, visibleSize, wallTop))
    {
        auto* view = IconView::create();
        view->setPosition(prop.position);
        view->show(prop.frame, prop.size);
        addChild(view);
    }
}

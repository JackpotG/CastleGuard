#pragma once

#include "axmol.h"
#include "ui/CocosGUI.h"

#include <string>

// 城堡城墙：墙面、墙顶平台、两座角塔、城门、城门铭牌和墙垛。三种玩法的战斗共用这一座城墙；
// 主城（闯关主页）把它接在城内地面的上方。矢量绘制，可独立创建和布局。
// 铭牌上的字由调用方给：闯关显示当前关数，其他玩法显示自己的名字。
class CastleWallView : public ax::Node
{
public:
    static CastleWallView* create();

    // 以“城内坐标”绘制，节点需放在 (0, -cityPanDistance) 处，见 MainScene。
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize);
    void setPlaque(const std::string& text);

private:
    bool init() override;

    ax::DrawNode* _art = nullptr;
    ax::ui::Text* _plaque = nullptr;
    std::string _plaqueText;
};

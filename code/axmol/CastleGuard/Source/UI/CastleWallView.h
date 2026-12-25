#pragma once

#include "axmol.h"
#include "ui/CocosGUI.h"

#include <string>

// 城堡城墙：墙面、墙顶步道、内外墙垛、两座角塔、门楼、城门（含火把）和铭牌。三种玩法的战斗共用这一座城墙；
// 主城（闯关主页）把它接在城内地面的上方。可独立创建和布局。
//
// 画面全部是图集精灵（美术见 Scene/CastleWallArt）：墙面、步道、墙垛按砖带分块平铺，
// 角塔、城门、门楼各一两张精灵，整堵墙大约三十个精灵，不再有逐帧提交的矢量顶点。
// 铭牌上的字由调用方给：闯关显示当前关数，其他玩法显示自己的名字。
class CastleWallView : public ax::Node
{
public:
    static CastleWallView* create(bool illustrated = false);

    // 以“城内坐标”摆放，节点需放在 (0, -cityPanDistance) 处，见 MainScene。
    void layout(const ax::Vec2& origin, const ax::Size& visibleSize);
    void setPlaque(const std::string& text);

private:
    bool init() override;
    void addPiece(const char* frame, float x, float y, float scaleX, float scaleY, int z);

    ax::Sprite* _illustration = nullptr;
    ax::Node* _pieces = nullptr;  // 全部精灵部件的容器，每次布局重建
    ax::ui::Text* _plaque = nullptr;
    std::string _plaqueText;
};

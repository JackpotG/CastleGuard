#include "UI/CastleWallView.h"
#include "Scene/KingdomLayout.h"
#include "UI/KingdomArt.h"

#include "Scene/CastleWallArt.h"
#include "Scene/CastleWorldLayout.h"
#include "UI/FlameView.h"
#include "UI/IconView.h"

#include <algorithm>
#include <string>

using namespace ax;
using namespace castle_wall_art;

namespace
{
// 部件的上下层次：靠后的先画。角塔盖住它脚下的墙垛，门楼压在城门之上，铭牌最上（数字文字节点在整个部件容器之上）。
constexpr int Z_GROUND = 0;     // 步道、墙面
constexpr int Z_MERLON = 1;     // 内外墙垛
constexpr int Z_TOWER = 2;      // 角塔塔身与塔顶平台
constexpr int Z_GATE = 3;
constexpr int Z_BARBICAN = 4;
constexpr int Z_FLAME = 5;
constexpr int Z_PLAQUE = 6;
}  // namespace

CastleWallView* CastleWallView::create(bool illustrated)
{
    auto* view = new CastleWallView();
    if (view->init())
    {
        if (illustrated)
        {
            view->_illustration = KingdomArt::place(view, "wall");
            view->_plaque->setVisible(false);  // 关数在战场页眉及王城入口显示
        }
        view->autorelease();
        return view;
    }
    delete view;
    return nullptr;
}

bool CastleWallView::init()
{
    if (!Node::init())
        return false;
    _pieces = Node::create();
    addChild(_pieces, 0);
    _plaque = ui::Text::create("1", "Arial", 24);
    _plaque->setTextColor(Color4B(243, 226, 165, 255));
    addChild(_plaque, 1);
    return true;
}

void CastleWallView::setPlaque(const std::string& text)
{
    if (text == _plaqueText)
        return;
    _plaqueText = text;
    _plaque->setString(text);
    // 铭牌宽约 64：按字符数缩小字号，一到两个字保持 24。
    const auto glyphs = std::count_if(text.begin(), text.end(), [](unsigned char c) { return (c & 0xC0) != 0x80; });
    _plaque->setFontSize(std::min(24.0f, 70.0f / static_cast<float>(std::max<std::ptrdiff_t>(1, glyphs))));
}

void CastleWallView::addPiece(const char* frame, float x, float y, float scaleX, float scaleY, int z)
{
    auto* piece = IconView::create();
    piece->show(frame);
    piece->setPosition(x, y);
    piece->setScale(scaleX, scaleY);
    _pieces->addChild(piece, z);
}

// 以“城内坐标”摆放整座城墙：墙脚在 cityWallBase，墙顶步道接到战场。节点本身要放在 -cityPanDistance 处，
// 这样步道正好落在战场底部，也和主城面板里城内的地面严丝合缝。
// 所有部件的位置和比例都与旧版矢量城墙的几何一一对应（见 castle_world_layout），只是换了画法、加了细节。
void CastleWallView::layout(const Vec2& origin, const Size& visibleSize)
{
    if (_illustration)
    {
        _illustration->setPosition(origin.x, origin.y + visibleSize.height);
        _illustration->setScale(visibleSize.width / _illustration->getContentSize().width,
            castle_world_layout::obliqueWallTop(visibleSize) / _illustration->getContentSize().height);
        return;
    }
    _pieces->removeAllChildren();

    const float left = origin.x;
    const float bottom = origin.y;
    const float w = visibleSize.width;
    const float h = visibleSize.height;
    const float cityTop = bottom + h;
    const float centerX = left + w * 0.5f;
    const float wallBase = bottom + castle_world_layout::cityWallBase(visibleSize);
    const float depth = castle_world_layout::platformDepth(visibleSize);
    const float faceH = castle_world_layout::faceHeight(visibleSize);
    const float faceTop = cityTop - depth;
    const float ux = w / REF_WIDTH;   // 随宽度缩放的部件（城门、门楼）
    const float uy = h / REF_HEIGHT;  // 随高度缩放的部件

    // 墙面与步道：按砖带分块，块宽在 TILE_WIDTH 上下略微拉伸以恰好铺满整个宽度。
    const int tiles = tileCount(w);
    const float tileW = w / static_cast<float>(tiles);
    const float tileScaleX = tileW / TILE_WIDTH;
    const float parapetY = faceTop - h * castle_world_layout::INNER_PARAPET_RATIO;
    for (int i = 0; i < tiles; ++i)
    {
        const float x = left + (static_cast<float>(i) + 0.5f) * tileW;
        addPiece(FRAME_WALK, x, faceTop + depth * 0.5f, tileScaleX, depth / WALK_HEIGHT, Z_GROUND);
        addPiece(FRAME_FACE, x, wallBase + faceH * 0.5f, tileScaleX, faceH / FACE_HEIGHT, Z_GROUND);
        addPiece(FRAME_MERLON_INNER, x, parapetY + 15.0f, tileScaleX, 1.0f, Z_MERLON);
        addPiece(FRAME_MERLON_OUTER, x, cityTop + 6.0f, tileScaleX, 1.0f, Z_MERLON);
    }

    // 角塔：塔身从比墙脚更靠近城内的塔脚一直砌到步道平面，塔顶平台与步道同高。
    for (const bool rightSide : {false, true})
    {
        const Rect deck = castle_world_layout::cornerTowerDeck(Rect(origin, visibleSize), cityTop, rightSide);
        const float footY = wallBase - h * castle_world_layout::TOWER_FOOT_DROP_RATIO;
        const float bodyH = deck.getMinY() - footY;
        const float scaleX = deck.size.width / TOWER_WIDTH;
        addPiece(FRAME_TOWER_FACE, deck.getMidX(), footY + bodyH * 0.5f, scaleX, bodyH / TOWER_FACE_HEIGHT, Z_TOWER);
        addPiece(FRAME_TOWER_DECK, deck.getMidX(), deck.getMidY(), scaleX, deck.size.height / WALK_HEIGHT, Z_TOWER);
    }

    // 城门与门楼：只画右半，左半用水平镜像，两半在中线互相盖住 SEAM_OVERLAP，不露缝。
    const float gateY = wallBase + faceH * 0.5f;
    addPiece(FRAME_GATE_HALF, centerX, gateY, ux, faceH / FACE_HEIGHT, Z_GATE);
    addPiece(FRAME_GATE_HALF, centerX, gateY, -ux, faceH / FACE_HEIGHT, Z_GATE);
    addPiece(FRAME_BARBICAN_HALF, centerX, faceTop, ux, uy, Z_BARBICAN);
    addPiece(FRAME_BARBICAN_HALF, centerX, faceTop, -ux, uy, Z_BARBICAN);

    // 城门两侧的火把：托架画在城门精灵里，火焰是摇曳的独立精灵。
    const float flameY = wallBase + (TORCH_HEIGHT_ABOVE_BASE + 1.6f) * (faceH / FACE_HEIGHT);
    for (const float side : {-1.0f, 1.0f})
    {
        auto* flame = FlameView::create();
        flame->setPosition(centerX + side * TORCH_OFFSET_X * ux, flameY);
        flame->setFlameScale(std::min(ux, uy));
        _pieces->addChild(flame, Z_FLAME);
    }

    // 铭牌：钉在城门左侧火把外面的墙面上（不压住火把），数字由文字节点盖在牌上。
    const Vec2 plaqueCenter(centerX - plaqueOffsetX(w, h), wallBase + h * 0.030f);
    const float scale = plaqueScale(w, h);
    addPiece(FRAME_PLAQUE, plaqueCenter.x, plaqueCenter.y, scale, scale, Z_PLAQUE);
    _plaque->setPosition(plaqueCenter);
}

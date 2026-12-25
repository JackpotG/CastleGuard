#pragma once

#include "axmol.h"

#include <cmath>
#include <functional>
#include <string>
#include <vector>

// 游戏美术图集：登记全部图标与战斗美术的矢量原稿，并负责载入烘焙结果 Content/atlas/<页名>.{png,plist}。
// 图集分成几“页”（独立的纹理）：游戏页放战斗与界面美术，主城页放主城地面与建筑，战场页放城墙外的熔岩与荒野装饰。
// 帧名全局唯一，显示方只用帧名，不关心帧在哪一页。
// 流程：矢量绘制函数 →（开发版导出器 IconSheetExporter 烘焙）→ PNG + plist → 运行时 IconView 显示精灵。
// 矢量绘制是唯一的图形来源，位图不手改；改了绘制代码或 progression-icons.json 后要重新导出。
namespace IconSheet
{
inline constexpr int PAGE_GAME = 0;  // game-art：图标、战斗、战斗界面、城墙
inline constexpr int PAGE_CITY = 1;  // city-art：主城地面与建筑
inline constexpr int PAGE_FIELD = 2;  // field-art：城墙外的战场：熔岩带与荒野地面装饰
inline constexpr int PAGE_PANEL = 3;  // panel-art：界面底板、标记与按钮图案
inline constexpr int PAGE_GROUND = 4; // ground-art：主城与战场地面
inline constexpr int PAGE_MOAT = 5;   // moat-art：熔岩河面与河岸
inline constexpr int PAGE_NUMBER = 6; // number-art：带描边的数字与符号
inline constexpr int PAGE_OATH = 7;   // oath-art：钟楼、机件、分层圣弓
inline constexpr int PAGE_MONSTERS = 8;  // 战斗和守城手记共享的高清立绘
inline constexpr int PAGE_ACTIONS = 9;   // 怪物攻击姿态、关节、武器和施法碎光
inline constexpr int PAGE_COUNT = 10;

struct PageInfo
{
    const char* name;  // 文件名主干：atlas/<name>.png 与 atlas/<name>.plist
    int maxHeight;     // 本页最高可用多少像素（实际高度取不小于用量的 2 的幂）
};
const PageInfo& pageInfo(int page);
std::string plistPath(int page);
std::string pngPath(int page);

// 烘焙分辨率是设计单位的倍数；显示时精灵缩小回 1/倍率。个别大而粗的图形可在登记里改用别的倍率。
inline constexpr float BAKE_SCALE = 2.0f;

struct Entry
{
    std::string frame;   // 稳定帧名，见 IconFrames、BattleFrames
    float half = 0;      // 图形位于 [-half, half]² 内（设计单位，含线宽），决定烘焙格大小
    float reference = 1; // draw 按此半径绘制；IconView 按 radius / reference 缩放
    bool tinted = false; // true：烘焙成白色，显示时用颜色着色
    // 在图形中心为原点的 DrawNode 上绘制矢量原稿。tinted 的帧用 tint 作色，其余忽略它。
    std::function<void(ax::DrawNode*, const ax::Color4F& tint)> draw;
    // 显示时落在节点原点的那个点，用相对图形中心的设计单位坐标表示。默认是中心；
    // 脚底、落点这类不在中心的基准点在这里指定，精灵的锚点由它推出。
    ax::Vec2 pivot = ax::Vec2::ZERO;
    float bake = 0;      // 本帧的烘焙倍率，0 表示用 BAKE_SCALE
    // 横向半宽。0 表示与 half 相同（方格）；城墙砖块、墙垛这类细长部件用它把格子做成长方形，
    // 这时 half 只管纵向。放在最后，前面的成员保持原有的聚合初始化顺序。
    float halfX = 0;
    int page = PAGE_GAME;  // 烘焙进哪一页
    // 数字等原稿由导出器创建为节点，在与矢量稿相同的坐标系中烘焙。
    std::function<ax::Node*(float bakeScale)> makeBakeSource;
};

// 本帧实际使用的烘焙倍率。
inline float bakeScale(const Entry& entry) { return entry.bake > 0.0f ? entry.bake : BAKE_SCALE; }
// 本帧在图集里占的像素宽、高（多数是正方形格，细长部件是长方形格）。
inline int cellWidth(const Entry& entry)
{
    return static_cast<int>(std::ceil((entry.halfX > 0.0f ? entry.halfX : entry.half) * 2.0f * bakeScale(entry)));
}
inline int cellHeight(const Entry& entry) { return static_cast<int>(std::ceil(entry.half * 2.0f * bakeScale(entry))); }

// 全部帧，顺序固定；导出器、测试和显示共用这一份登记。
const std::vector<Entry>& entries();
const Entry* find(const std::string& frame);
// 某一页的全部帧，顺序与 entries() 中的相对顺序一致。
std::vector<const Entry*> entriesOfPage(int page);

// 载入图集并为纹理生成 mipmap。资源缺失时记录错误。
bool load(int page);
ax::SpriteFrame* loadFrame(const Entry& entry);
ax::SpriteFrame* loadFrame(const std::string& frame);
}  // namespace IconSheet

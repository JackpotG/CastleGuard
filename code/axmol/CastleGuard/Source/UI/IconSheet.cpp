#include "UI/IconSheet.h"

#include "Battle/BattleArt.h"
#include "Scene/BattlefieldArt.h"
#include "Scene/CastleWallArt.h"
#include "Scene/CityGroundArt.h"
#include "Scene/GroundArt.h"
#include "Scene/MoatArt.h"
#include "Scene/LavaArt.h"
#include "Scene/WallFacilityArt.h"
#include "Scene/WallSupplyArt.h"
#include "UI/CityBuildingArt.h"
#include "UI/HudArt.h"
#include "UI/IconArt.h"
#include "UI/IconFrames.h"
#include "UI/NumberView.h"
#include "UI/OathArt.h"
#include "UI/PanelArt.h"
#include "UI/ProgressionIcons.h"
#include "UI/UpgradeVisuals.h"

#include <unordered_map>
#include <unordered_set>

using namespace ax;

namespace IconSheet
{
namespace
{
// 目录图标的范围是 ±27（含线宽），按 29 的参考半径绘制。
constexpr float PROGRESSION_HALF = 28.0f;
constexpr float PROGRESSION_REFERENCE = 29.0f;

Entry fixedEntry(const char* frame, float half, void (*art)(DrawNode*))
{
    return Entry{frame, half, 1.0f, false, [art](DrawNode* node, const Color4F&) { art(node); }};
}

std::vector<Entry> build()
{
    std::vector<Entry> result;
    for (const auto& id : ProgressionIcons::ids())
    {
        result.push_back(Entry{IconFrames::progression(id), PROGRESSION_HALF, PROGRESSION_REFERENCE, false,
            [id](DrawNode* node, const Color4F& tint) {
                ProgressionIcons::draw(node, id, "", "", PROGRESSION_REFERENCE, tint.a);
            }});
    }

    using UpgradeVisuals::StatusIcon;
    for (const auto icon : {StatusIcon::Lock, StatusIcon::Check, StatusIcon::Up})
    {
        for (const int radius : UpgradeVisuals::STATUS_RADII)
        {
            Entry entry{UpgradeVisuals::statusFrame(icon, radius), radius + 3.0f,
                static_cast<float>(radius), true,
                [icon, radius](DrawNode* node, const Color4F& tint) {
                    UpgradeVisuals::drawStatus(node, icon, Vec2::ZERO, static_cast<float>(radius), tint);
                }};
            // 挂锁只有 12 至 16 个单位大，却有圆弧、圆角和锁孔，2 倍烘焙缩小后细节会糊成一团，按 4 倍烘焙。
            if (icon == StatusIcon::Lock) entry.bake = UpgradeVisuals::LOCK_BAKE_SCALE;
            result.push_back(std::move(entry));
        }
    }
    for (const auto currency : {Currency::Coins, Currency::Crystals})
    {
        for (const int radius : UpgradeVisuals::CURRENCY_RADII)
        {
            result.push_back(Entry{UpgradeVisuals::currencyFrame(currency, radius), radius + 3.0f,
                static_cast<float>(radius), false,
                [currency, radius](DrawNode* node, const Color4F&) {
                    UpgradeVisuals::drawCurrency(node, currency, Vec2::ZERO, static_cast<float>(radius));
                }});
        }
    }

    result.push_back(fixedEntry(IconFrames::CHOICE_COINS, 26, IconArt::drawChoiceCoins));
    result.push_back(fixedEntry(IconFrames::CHOICE_CRYSTALS, 28, IconArt::drawChoiceCrystals));
    result.push_back(fixedEntry(IconFrames::CHOICE_SUPPLIES, 40, IconArt::drawChoiceSupplies));
    result.push_back(fixedEntry(IconFrames::CHOICE_WALL_KIT, 30, IconArt::drawChoiceWallKit));
    result.push_back(fixedEntry(IconFrames::CHOICE_MANA_CHARM, 30, IconArt::drawChoiceManaCharm));
    result.push_back(fixedEntry(IconFrames::RESULT_TARGET, 32, IconArt::drawResultTarget));
    result.push_back(fixedEntry(IconFrames::RESULT_COIN, 28, IconArt::drawResultCoin));
    result.push_back(fixedEntry(IconFrames::RESULT_CRYSTAL, 28, IconArt::drawResultCrystal));
    result.push_back(fixedEntry(IconFrames::UI_CLOSE, 26, IconArt::drawClose));
    result.push_back(fixedEntry(IconFrames::UI_GEAR, 22, IconArt::drawGear));
    result.push_back(fixedEntry(IconFrames::PICKUP_COIN, 10, IconArt::drawPickupCoin));
    result.push_back(fixedEntry(IconFrames::PICKUP_POPUP_COIN, 10, IconArt::drawPickupPopupCoin));

    // 战斗美术：怪物、状态标记、弓箭、弹丸、特效部件（原稿在 Battle/BattleArt）
    for (auto& entry : BattleArt::sheetEntries()) result.push_back(std::move(entry));
    // 战斗界面部件：技能按钮、冷却刻度、锁角标、魔法塔的魔法弹（原稿在 UI/HudArt）
    for (auto& entry : HudArt::sheetEntries()) result.push_back(std::move(entry));
    // 战场地面装饰：树、石头、草丛（原稿在 Scene/BattlefieldArt）
    for (auto& entry : battlefield_art::sheetEntries()) result.push_back(std::move(entry));
    // 城墙边的补给箱（原稿在 Scene/WallSupplyArt）
    for (auto& entry : wall_supply_art::sheetEntries()) result.push_back(std::move(entry));
    // 城墙本体：墙面、步道、墙垛、角塔、门楼、城门、铭牌、弓座（原稿在 Scene/CastleWallArt）
    for (auto& entry : castle_wall_art::sheetEntries()) result.push_back(std::move(entry));
    // 城墙设施：魔法塔、弩炮、滚油锅、火盆、战旗、火焰（原稿在 Scene/WallFacilityArt）
    for (auto& entry : wall_facility_art::sheetEntries()) result.push_back(std::move(entry));
    // 主城（单独一页图集）：地面圆盘（原稿在 Scene/CityGroundArt）、建筑（原稿在 UI/CityBuildingArt）
    for (auto& entry : city_ground_art::sheetEntries()) result.push_back(std::move(entry));
    for (auto& entry : city_building_art::sheetEntries()) result.push_back(std::move(entry));
    // 战场页：熔岩带的流纹、浮渣、岸石、气泡与火星（原稿在 Scene/LavaArt）
    for (auto& entry : lava_art::sheetEntries()) result.push_back(std::move(entry));
    for (auto& entry : panel_art::sheetEntries()) result.push_back(std::move(entry));
    for (auto& entry : ground_art::sheetEntries()) result.push_back(std::move(entry));
    for (auto& entry : moat_art::sheetEntries()) result.push_back(std::move(entry));
    for (auto& entry : number_art::sheetEntries()) result.push_back(std::move(entry));
    for (auto& entry : oath_art::sheetEntries()) result.push_back(std::move(entry));
    for (auto& entry : BattleArt::monsterParts()) result.push_back(std::move(entry));
    return result;
}
}  // namespace

const PageInfo& pageInfo(int page)
{
    static const PageInfo pages[PAGE_COUNT] = {{"game-art", 2048}, {"city-art", 1024}, {"field-art", 1024},
                                              {"panel-art", 512}, {"ground-art", 2048}, {"moat-art", 1024},
                                              {"number-art", 512}, {"oath-art", 2048}, {"monsters", 2048},
                                              {"monster-action", 2048}};
    return pages[page >= 0 && page < PAGE_COUNT ? page : PAGE_GAME];
}

std::string plistPath(int page)
{
    return std::string("atlas/") + pageInfo(page).name + ".plist";
}

std::string pngPath(int page)
{
    return std::string("atlas/") + pageInfo(page).name + ".png";
}

const std::vector<Entry>& entries()
{
    static const auto all = build();
    return all;
}

const Entry* find(const std::string& frame)
{
    static const auto index = [] {
        std::unordered_map<std::string, const Entry*> map;
        for (const auto& entry : entries()) map.emplace(entry.frame, &entry);
        return map;
    }();
    const auto found = index.find(frame);
    return found == index.end() ? nullptr : found->second;
}

std::vector<const Entry*> entriesOfPage(int page)
{
    std::vector<const Entry*> result;
    for (const auto& entry : entries())
        if (entry.page == page) result.push_back(&entry);
    return result;
}

bool load(int page)
{
    // Packaged resources are fixed for the running game. Avoid hitting the filesystem on every draw
    // request if a page failed to load.
    static bool unavailable[PAGE_COUNT] = {};
    if (page < 0 || page >= PAGE_COUNT || unavailable[page]) return false;
    const std::string plist = plistPath(page);
    auto* cache = SpriteFrameCache::getInstance();
    if (!cache->isSpriteFramesWithFileLoaded(plist))
    {
        auto* files = FileUtils::getInstance();
        const auto png = pngPath(page);
        if (!files->isFileExist(plist) || !files->isFileExist(png))
        {
            AXLOGE("[IconSheet] atlas is incomplete; expected {} and {}", plist, png);
            unavailable[page] = true;
            return false;
        }
        cache->addSpriteFramesWithFile(plist);
    }
    // 任取本页一帧找到图集纹理；图标缩小显示时用 mipmap 抑制锯齿。图集是 2 的幂尺寸，满足 mipmap 要求。
    const auto onPage = entriesOfPage(page);
    auto* frame = onPage.empty() ? nullptr : cache->findFrame(onPage.front()->frame);
    if (!frame || !frame->getTexture())
    {
        AXLOGE("[IconSheet] atlas {} has no usable texture", plist);
        unavailable[page] = true;
        return false;
    }
    auto* texture = frame->getTexture();
    if (!texture->hasMipmaps())
    {
        texture->generateMipmap();
        texture->setTexParameters(Texture2D::TexParams(backend::SamplerFilter::LINEAR,
            backend::SamplerFilter::LINEAR_MIPMAP_LINEAR, backend::SamplerAddressMode::CLAMP_TO_EDGE,
            backend::SamplerAddressMode::CLAMP_TO_EDGE));
    }
    return true;
}

SpriteFrame* loadFrame(const Entry& entry)
{
    if (!load(entry.page)) return nullptr;
    auto* frame = SpriteFrameCache::getInstance()->findFrame(entry.frame);
    if (frame && frame->getTexture()) return frame;
    static std::unordered_set<std::string> reported;
    if (reported.insert(entry.frame).second)
        AXLOGE("[IconSheet] frame '{}' is missing from {}", entry.frame, plistPath(entry.page));
    return nullptr;
}

SpriteFrame* loadFrame(const std::string& frame)
{
    const auto* entry = find(frame);
    if (entry) return loadFrame(*entry);
    AXLOGE("[IconSheet] unknown frame '{}'", frame);
    return nullptr;
}
}  // namespace IconSheet

#include "UI/IconFrames.h"
#include "UI/HudArt.h"
#include "UI/IconSheet.h"
#include "UI/PanelArt.h"
#include "UI/ProgressionIcons.h"
#include "UI/UpgradeVisuals.h"
#include "doctest/doctest.h"
#include "rapidjson/document.h"

#include <cmath>
#include <cstdio>
#include <limits>
#include <set>

using namespace ax;

namespace
{
struct IntRect
{
    int x = 0, y = 0, w = 0, h = 0;
};

IntRect parseRect(const std::string& text)
{
    IntRect rect;
    REQUIRE_MESSAGE(std::sscanf(text.c_str(), "{{%d,%d},{%d,%d}}", &rect.x, &rect.y, &rect.w, &rect.h) == 4, text);
    return rect;
}

struct RadialBounds
{
    float inner = std::numeric_limits<float>::infinity();
    float outer = 0.0f;
};

RadialBounds atlasRadialBounds(Image& image, const ValueMap& frames, const IconSheet::Entry& entry,
                               float radius = 0.0f)
{
    const auto rect = parseRect(frames.at(entry.frame).asValueMap().at("textureRect").asString());
    const auto bake = IconSheet::bakeScale(entry);
    const float scale = (radius > 0.0f ? radius / entry.reference : 1.0f) / bake;
    RadialBounds bounds;
    for (int y = 0; y < rect.h; ++y)
        for (int x = 0; x < rect.w; ++x)
        {
            const auto offset = (static_cast<size_t>(rect.y + y) * image.getWidth() + rect.x + x) * 4;
            if (image.getData()[offset + 3] <= 4) continue;
            const float distance = std::hypot(x + 0.5f - rect.w * 0.5f, y + 0.5f - rect.h * 0.5f);
            const float pixelRadius = 0.707107f;
            bounds.inner = std::min(bounds.inner, (distance - pixelRadius) * scale);
            bounds.outer = std::max(bounds.outer, (distance + pixelRadius) * scale);
        }
    REQUIRE(bounds.outer > 0.0f);
    return bounds;
}

// 图标目录里第一个带别名的图标，以及它的第一个别名。
std::pair<std::string, std::string> firstAliased()
{
    rapidjson::Document doc;
    const auto json = FileUtils::getInstance()->getStringFromFile("config/progression-icons.json");
    doc.Parse(json.c_str());
    REQUIRE_FALSE(doc.HasParseError());
    for (const auto& icon : doc["icons"].GetArray())
        if (!icon["aliases"].GetArray().Empty())
            return {icon["id"].GetString(), icon["aliases"][0].GetString()};
    FAIL("the catalog has no aliased icon");
    return {};
}
}  // namespace

TEST_SUITE("IconSheet")
{
    TEST_CASE("every registered frame has a unique name and a positive size")
    {
        std::set<std::string> names;
        for (const auto& entry : IconSheet::entries())
        {
            INFO(entry.frame);
            CHECK(names.insert(entry.frame).second);
            CHECK(entry.half > 0);
            CHECK(entry.reference > 0);
            CHECK(static_cast<bool>(entry.draw) != static_cast<bool>(entry.makeBakeSource));
        }
        CHECK(IconSheet::find(IconFrames::UI_GEAR) != nullptr);
        CHECK(IconSheet::find("no/such-frame") == nullptr);
    }

    TEST_CASE("every catalog icon and every runtime radius is registered")
    {
        const auto ids = ProgressionIcons::ids();
        REQUIRE_FALSE(ids.empty());
        for (const auto& id : ids)
        {
            INFO(id);
            CHECK(IconSheet::find(IconFrames::progression(id)) != nullptr);
        }
        for (const int radius : UpgradeVisuals::STATUS_RADII)
            for (const auto icon : {UpgradeVisuals::StatusIcon::Lock, UpgradeVisuals::StatusIcon::Check,
                                    UpgradeVisuals::StatusIcon::Up})
                CHECK(IconSheet::find(UpgradeVisuals::statusFrame(icon, radius)) != nullptr);
        for (const int radius : UpgradeVisuals::CURRENCY_RADII)
            for (const auto currency : {Currency::Coins, Currency::Crystals})
                CHECK(IconSheet::find(UpgradeVisuals::currencyFrame(currency, radius)) != nullptr);
    }

    TEST_CASE("the circular glyph masks meet the rings and preserve the original icon scale")
    {
        auto* files = FileUtils::getInstance();
        Image game, panel;
        REQUIRE(game.initWithImageFile(IconSheet::pngPath(IconSheet::PAGE_GAME)));
        REQUIRE(panel.initWithImageFile(IconSheet::pngPath(IconSheet::PAGE_PANEL)));
        REQUIRE(game.getDataLen() == static_cast<ssize_t>(game.getWidth()) * game.getHeight() * 4);
        REQUIRE(panel.getDataLen() == static_cast<ssize_t>(panel.getWidth()) * panel.getHeight() * 4);
        const auto gameFrames = files->getValueMapFromFile(IconSheet::plistPath(IconSheet::PAGE_GAME)).at("frames").asValueMap();
        const auto panelFrames = files->getValueMapFromFile(IconSheet::plistPath(IconSheet::PAGE_PANEL)).at("frames").asValueMap();
        const auto* treeRing = IconSheet::find(panel_art::ICON_RIM);
        const auto* skillRing = IconSheet::find(HudFrames::SKILL_RING);
        const auto* mask = IconSheet::find(HudFrames::DISC);
        REQUIRE(treeRing != nullptr);
        REQUIRE(skillRing != nullptr);
        REQUIRE(mask != nullptr);
        const auto treeRim = atlasRadialBounds(panel, panelFrames, *treeRing);
        const auto skillRim = atlasRadialBounds(game, gameFrames, *skillRing);
        const auto treeMask = atlasRadialBounds(game, gameFrames, *mask, panel_art::ICON_RADIUS);
        const auto skillMask = atlasRadialBounds(game, gameFrames, *mask, HudArt::SKILL_INNER_RADIUS);
        CHECK(treeMask.outer >= treeRim.inner);
        CHECK(treeMask.outer <= treeRim.outer);
        CHECK(skillMask.outer >= skillRim.inner);
        CHECK(skillMask.outer <= skillRim.inner + 2.0f);
        for (const auto& id : ProgressionIcons::ids())
        {
            INFO(id);
            const auto* entry = IconSheet::find(IconFrames::progression(id));
            REQUIRE(entry != nullptr);
            const auto tree = atlasRadialBounds(game, gameFrames, *entry, panel_art::ICON_RADIUS);
            const auto skill = atlasRadialBounds(game, gameFrames, *entry, HudArt::SKILL_GLYPH_RADIUS);
            // 仅裁去贴边笔画，避免新图标设计超出圆框太多而被截掉主体。
            CHECK(tree.outer <= treeMask.outer + 3.0f);
            CHECK(skill.outer <= skillMask.outer + 2.0f);
        }
        const auto* badgeRing = IconSheet::find(panel_art::BADGE_RIM);
        REQUIRE(badgeRing != nullptr);
        const float badgeInner = atlasRadialBounds(panel, panelFrames, *badgeRing).inner;
        for (const auto icon : {UpgradeVisuals::StatusIcon::Lock, UpgradeVisuals::StatusIcon::Check,
                                UpgradeVisuals::StatusIcon::Up})
        {
            const auto* entry = IconSheet::find(UpgradeVisuals::statusFrame(icon, 6));
            REQUIRE(entry != nullptr);
            INFO(entry->frame);
            CHECK(atlasRadialBounds(game, gameFrames, *entry).outer + 1.0f <= badgeInner);
        }
    }

    TEST_CASE("icon resolution prefers the explicit id, then key aliases, then attribute aliases, then generic")
    {
        const auto [id, alias] = firstAliased();
        const auto ids = ProgressionIcons::ids();
        REQUIRE(ids.size() >= 2);
        const std::string other = ids[0] == id ? ids[1] : ids[0];

        CHECK(ProgressionIcons::resolve(id, "", "") == id);
        CHECK(ProgressionIcons::resolve("", alias, "") == id);
        CHECK(ProgressionIcons::resolve("", "unknown-key", alias) == id);
        CHECK(ProgressionIcons::resolve(other, alias, alias) == other);
        CHECK(ProgressionIcons::resolve("", id, alias) == id);
        CHECK(ProgressionIcons::resolve("unknown", "unknown", "unknown") == "generic");
        // 显式图标 id 不看别名：把别名当作图标 id 传入时不命中，退回 generic。
        CHECK(ProgressionIcons::resolve(alias, "", "") == "generic");
    }

    TEST_CASE("every frame belongs to an existing page, and every page has frames")
    {
        for (const auto& entry : IconSheet::entries())
        {
            INFO(entry.frame);
            CHECK(entry.page >= 0);
            CHECK(entry.page < IconSheet::PAGE_COUNT);
        }
        for (int page = 0; page < IconSheet::PAGE_COUNT; ++page)
        {
            INFO(IconSheet::pageInfo(page).name);
            CHECK_FALSE(IconSheet::entriesOfPage(page).empty());
            CHECK(IconSheet::pageInfo(page).maxHeight >= 512);
        }
    }

    TEST_CASE("the committed atlas pages match the registry")
    {
        auto* files = FileUtils::getInstance();
        const auto isPowerOfTwo = [](int value) { return value > 0 && (value & (value - 1)) == 0; };
        size_t frameTotal = 0;
        for (int page = 0; page < IconSheet::PAGE_COUNT; ++page)
        {
            const std::string name = IconSheet::pageInfo(page).name;
            INFO(name);
            REQUIRE(files->isFileExist(IconSheet::pngPath(page)));
            const ValueMap plist = files->getValueMapFromFile(IconSheet::plistPath(page));
            REQUIRE_FALSE(plist.empty());

            const auto& meta = plist.at("metadata").asValueMap();
            CHECK(meta.at("format").asInt() == 3);
            CHECK(meta.at("realTextureFileName").asString() == name + ".png");
            // 图标目录或烘焙倍率变了而没重新导出，会在这里失败；矢量绘制代码变了请运行 CG_CHECK_UI_ICONS。
            CHECK_MESSAGE(meta.at("sourceHash").asString() == ProgressionIcons::catalogHash(),
                          "progression-icons.json changed after the atlas was exported; re-export it (docs/17)");
            CHECK(meta.at("bakeScale").asFloat() == doctest::Approx(IconSheet::BAKE_SCALE));

            int atlasW = 0, atlasH = 0;
            REQUIRE(std::sscanf(meta.at("size").asString().c_str(), "{%d,%d}", &atlasW, &atlasH) == 2);
            CHECK(isPowerOfTwo(atlasW));  // mipmap 需要 2 的幂尺寸
            CHECK(isPowerOfTwo(atlasH));
            CHECK(atlasH <= IconSheet::pageInfo(page).maxHeight);

            const auto& frames = plist.at("frames").asValueMap();
            const auto onPage = IconSheet::entriesOfPage(page);
            CHECK(frames.size() == onPage.size());
            frameTotal += onPage.size();
            std::vector<IntRect> rects;
            for (const auto* entry : onPage)
            {
                INFO(entry->frame);
                const auto found = frames.find(entry->frame);
                REQUIRE(found != frames.end());
                const auto& frame = found->second.asValueMap();
                const IntRect rect = parseRect(frame.at("textureRect").asString());
                CHECK(rect.w == IconSheet::cellWidth(*entry));  // 图标登记的范围变了而没重新导出
                CHECK(rect.h == IconSheet::cellHeight(*entry));
                CHECK(rect.x >= 0);
                CHECK(rect.y >= 0);
                CHECK(rect.x + rect.w <= atlasW);
                CHECK(rect.y + rect.h <= atlasH);
                CHECK_FALSE(frame.at("textureRotated").asBool());
                rects.push_back(rect);
            }
            for (size_t i = 0; i < rects.size(); ++i)
                for (size_t j = i + 1; j < rects.size(); ++j)
                {
                    const bool apart = rects[i].x + rects[i].w <= rects[j].x || rects[j].x + rects[j].w <= rects[i].x ||
                                       rects[i].y + rects[i].h <= rects[j].y || rects[j].y + rects[j].h <= rects[i].y;
                    CHECK_MESSAGE(apart, onPage[i]->frame << " overlaps " << onPage[j]->frame);
                }
        }
        CHECK(frameTotal == IconSheet::entries().size());
    }
}

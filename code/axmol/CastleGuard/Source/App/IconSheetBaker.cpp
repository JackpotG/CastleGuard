#include "App/IconSheetBaker.h"

#include "UI/ProgressionIcons.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <numeric>

using namespace ax;

namespace IconSheetBaker
{
namespace
{
constexpr int ATLAS_WIDTH = 1024;
constexpr int PADDING = 4;     // 格间留白：缩小显示和 mipmap 采样不会串到邻格
constexpr int CLIP_ALPHA = 4;  // 格子最外圈出现高于此值的透明度，说明图标超出了登记的范围

// 矩形装箱（MaxRects，最佳短边匹配）。每个格子在左、上两侧各留 PADDING 的间隔，
// 所以任意两格之间、格与图集边缘之间都不会相贴。全是整数运算，结果在各平台完全一致。
struct Region
{
    int x, y, w, h;
};

bool intersects(const Region& a, const Region& b)
{
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

bool contains(const Region& outer, const Region& inner)
{
    return inner.x >= outer.x && inner.y >= outer.y && inner.x + inner.w <= outer.x + outer.w &&
           inner.y + inner.h <= outer.y + outer.h;
}

// 选空闲区域的规则。最佳短边匹配适合排得很满的页；左下优先（尽量放低、再靠左）适合大块不多的稀疏页，
// 它会把第二块排到第一块的旁边，而不是下方。
enum class Rule
{
    ShortSide,
    BottomLeft,
};

// 按给定顺序装入；成功返回 true，并给出实际用到的行数。binHeight 只是上限，不是结果高度。
bool pack(const std::vector<const IconSheet::Entry*>& cells, const std::vector<size_t>& order, int binHeight,
          Rule rule, std::vector<Slot>& slots, int& usedRows)
{
    std::vector<Region> free{{0, 0, ATLAS_WIDTH, binHeight}};
    usedRows = 0;
    for (const size_t i : order)
    {
        const int w = IconSheet::cellWidth(*cells[i]);
        const int h = IconSheet::cellHeight(*cells[i]);
        const int needW = w + PADDING;
        const int needH = h + PADDING;

        const Region* best = nullptr;
        long long bestKey[4] = {0, 0, 0, 0};
        for (const auto& region : free)
        {
            if (region.w < needW || region.h < needH) continue;
            long long key[4];
            if (rule == Rule::ShortSide)
            {
                key[0] = std::min(region.w - needW, region.h - needH);
                key[1] = std::max(region.w - needW, region.h - needH);
                key[2] = region.y;
                key[3] = region.x;
            }
            else
            {
                key[0] = region.y + needH;  // 放下后的底边，越低越好
                key[1] = region.x;
                key[2] = region.y;
                key[3] = 0;
            }
            if (!best || std::lexicographical_compare(key, key + 4, bestKey, bestKey + 4))
            {
                best = &region;
                std::copy(key, key + 4, bestKey);
            }
        }
        if (!best) return false;

        const Region placed{best->x, best->y, needW, needH};
        slots[i] = Slot{cells[i], placed.x + PADDING, placed.y + PADDING, w, h};
        usedRows = std::max(usedRows, placed.y + needH);

        // 把与新格相交的空闲区域切开，再剔除被别的空闲区域包含的碎块。
        std::vector<Region> next;
        for (const auto& region : free)
        {
            if (!intersects(region, placed))
            {
                next.push_back(region);
                continue;
            }
            if (placed.x > region.x) next.push_back({region.x, region.y, placed.x - region.x, region.h});
            if (placed.x + placed.w < region.x + region.w)
                next.push_back({placed.x + placed.w, region.y, region.x + region.w - placed.x - placed.w, region.h});
            if (placed.y > region.y) next.push_back({region.x, region.y, region.w, placed.y - region.y});
            if (placed.y + placed.h < region.y + region.h)
                next.push_back({region.x, placed.y + placed.h, region.w, region.y + region.h - placed.y - placed.h});
        }
        free.clear();
        for (size_t a = 0; a < next.size(); ++a)
        {
            bool inside = false;
            for (size_t b = 0; b < next.size() && !inside; ++b)
                inside = a != b && contains(next[b], next[a]) && (!contains(next[a], next[b]) || b < a);
            if (!inside) free.push_back(next[a]);
        }
    }
    return true;
}

// 排布某一页：试几种排序，取占用行数最少的一种。返回图集高度（2 的幂），放不下返回 0。
int layout(int page, std::vector<Slot>& slots)
{
    const auto cells = IconSheet::entriesOfPage(page);
    const int maxHeight = IconSheet::pageInfo(page).maxHeight;
    slots.assign(cells.size(), Slot{});
    std::vector<size_t> base(cells.size());
    std::iota(base.begin(), base.end(), size_t{0});

    using Key = int (*)(const IconSheet::Entry&);
    const Key keys[] = {
        [](const IconSheet::Entry& e) { return IconSheet::cellHeight(e); },
        [](const IconSheet::Entry& e) { return IconSheet::cellWidth(e) * IconSheet::cellHeight(e); },
        [](const IconSheet::Entry& e) { return std::max(IconSheet::cellWidth(e), IconSheet::cellHeight(e)); },
        [](const IconSheet::Entry& e) { return IconSheet::cellWidth(e); },
    };

    // 先试最佳短边匹配（已提交的游戏页就是这样排的），再试左下优先；只有严格更省才换，平手保留先试的结果，
    // 这样已经排满的页不会因为加了新规则而无谓地改变布局。
    std::vector<Slot> best;
    int bestRows = 0;
    for (const Rule rule : {Rule::ShortSide, Rule::BottomLeft})
        for (const Key key : keys)
        {
            auto order = base;
            std::stable_sort(order.begin(), order.end(),
                             [&](size_t a, size_t b) { return key(*cells[a]) > key(*cells[b]); });
            std::vector<Slot> trial(cells.size());
            int rows = 0;
            if (pack(cells, order, maxHeight, rule, trial, rows) && (bestRows == 0 || rows < bestRows))
            {
                best = std::move(trial);
                bestRows = rows;
            }
        }
    if (bestRows == 0) return 0;
    slots = std::move(best);
    AXLOGI("[IconSheet] page {} layout uses {} of {} rows", IconSheet::pageInfo(page).name, bestRows, maxHeight);
    int height = 1;
    while (height < bestRows) height *= 2;
    return height <= maxHeight ? height : 0;
}

// 逐格检查读回的图像：每格都有内容、内容不触及格边、格外没有任何像素。
// 前两项抓“图标超出登记范围”，最后一项抓“读回的行序与预期相反”。
bool verify(const uint8_t* rgba, int width, int height, const std::vector<Slot>& slots, std::string& why)
{
    const auto alpha = [&](int x, int y) { return rgba[(static_cast<size_t>(y) * width + x) * 4 + 3]; };
    size_t total = 0, inside = 0;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            if (alpha(x, y) > 0) ++total;
    for (const auto& slot : slots)
    {
        size_t count = 0;
        for (int y = slot.y; y < slot.y + slot.h; ++y)
            for (int x = slot.x; x < slot.x + slot.w; ++x)
            {
                if (alpha(x, y) == 0) continue;
                ++count;
                const bool edge = x == slot.x || x == slot.x + slot.w - 1 || y == slot.y || y == slot.y + slot.h - 1;
                if (edge && alpha(x, y) > CLIP_ALPHA)
                {
                    why = "icon touches its cell edge (increase 'half'): " + slot.entry->frame + " at cell pixel (" +
                          std::to_string(x - slot.x) + "," + std::to_string(y - slot.y) + ") of " +
                          std::to_string(slot.w) + "x" + std::to_string(slot.h);
                    return false;
                }
            }
        if (count == 0)
        {
            why = "cell is empty: " + slot.entry->frame;
            return false;
        }
        inside += count;
    }
    if (inside != total)
    {
        why = "pixels outside every cell: " + std::to_string(total - inside);
        return false;
    }
    return true;
}

void flipRows(uint8_t* rgba, int width, int height)
{
    const size_t row = static_cast<size_t>(width) * 4;
    std::vector<uint8_t> temp(row);
    for (int y = 0; y < height / 2; ++y)
    {
        uint8_t* a = rgba + y * row;
        uint8_t* b = rgba + (height - 1 - y) * row;
        std::copy(a, a + row, temp.begin());
        std::copy(b, b + row, a);
        std::copy(temp.begin(), temp.end(), b);
    }
}

// 烘焙期间需要保持存活的对象；读回完成、回调返回后一起释放。
struct Keepalive
{
    RenderTexture* target = nullptr;
    std::vector<Node*> art;
    ~Keepalive()
    {
        for (auto* node : art) node->release();
        if (target) target->release();
    }
};
}  // namespace

void bake(int page, std::function<void(Outcome)> done)
{
    auto* director = Director::getInstance();
    Result result;
    result.page = page;
    result.height = layout(page, result.slots);
    result.width = ATLAS_WIDTH;
    if (result.height == 0)
    {
        done(Outcome{std::string("icons do not fit in the ") + IconSheet::pageInfo(page).name + " atlas page (1024x" +
                         std::to_string(IconSheet::pageInfo(page).maxHeight) + ")",
                     {}});
        return;
    }
    AXLOGI("[IconSheet] baking page {}: {} frames into {}x{} (default scale {})", IconSheet::pageInfo(page).name,
           result.slots.size(), result.width, result.height, IconSheet::BAKE_SCALE);

    auto keep = std::make_shared<Keepalive>();
    keep->target = RenderTexture::create(result.width, result.height, backend::PixelFormat::RGBA8);
    keep->target->retain();
    for (const auto& slot : result.slots)
    {
        Node* art = nullptr;
        if (slot.entry->makeBakeSource)
            art = slot.entry->makeBakeSource(IconSheet::bakeScale(*slot.entry));
        else if (slot.entry->draw)
        {
            auto* draft = DrawNode::create();
            slot.entry->draw(draft, Color4F::WHITE);
            art = draft;
        }
        if (!art)
        {
            done(Outcome{"could not create bake source for " + slot.entry->frame, {}});
            return;
        }
        art->setScale(IconSheet::bakeScale(*slot.entry));
        // 渲染目标坐标自下而上；图像坐标自上而下，verify 会确认实际读回的行序。
        art->setPosition(Vec2(slot.x + slot.w * 0.5f, result.height - (slot.y + slot.h * 0.5f)));
        art->retain();
        keep->art.push_back(art);
    }
    keep->target->beginWithClear(0, 0, 0, 0);
    for (auto* art : keep->art)
        art->visit(director->getRenderer(), Mat4::IDENTITY, 0);
    keep->target->end();
    auto readback = [keep, result = std::move(result), done = std::move(done)](RefPtr<Image> image) mutable {
        if (!image || image->getWidth() != result.width || image->getHeight() != result.height ||
            image->getDataLen() != static_cast<ssize_t>(result.width) * result.height * 4)
        {
            done(Outcome{"readback image is missing or has an unexpected size/format", {}});
            return;
        }
        std::string why;
        if (!verify(image->getData(), result.width, result.height, result.slots, why))
        {
            // 行序与预期相反时翻转后再试一次；仍不通过说明图标本身有问题。
            const std::string first = why;
            flipRows(image->getData(), result.width, result.height);
            result.flipped = true;
            if (!verify(image->getData(), result.width, result.height, result.slots, why))
            {
                // 两种行序都不通过：哪一种是真实行序要看图集本身，两条原因都给出来；
                // 设了 CG_BAKE_DUMP 就把读回的图像存下来供查看（已翻转过的行序）
                if (const char* dump = std::getenv("CG_BAKE_DUMP"); dump && *dump)
                {
                    flipRows(image->getData(), result.width, result.height);  // 还原成读回时的行序
                    if (image->hasPremultipliedAlpha()) image->reversePremultipliedAlpha();
                    image->saveToFile(dump, false);
                }
                done(Outcome{first + " [as read] / " + why + " [rows flipped]", {}});
                return;
            }
        }
        result.image = image;
        done(Outcome{"", std::move(result)});
    };
    // OpenGL reads immediately. Queue the readback behind RenderTexture::end(), after the draw commands.
    auto* renderer = director->getRenderer();
    auto* command = renderer->nextCallbackCommand();
    command->init(0);
    command->func = [keep, readback = std::move(readback)]() mutable {
        keep->target->newImage(std::move(readback));
    };
    renderer->addCommand(command);
}

std::string plistText(const Result& result, const std::string& pngName)
{
    std::string text =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
        "<plist version=\"1.0\">\n<dict>\n  <key>frames</key>\n  <dict>\n";
    for (const auto& slot : result.slots)
    {
        const std::string size = StringUtils::format("{%d,%d}", slot.w, slot.h);
        text += "    <key>" + slot.entry->frame + "</key>\n    <dict>\n"
                "      <key>aliases</key>\n      <array/>\n"
                "      <key>spriteOffset</key>\n      <string>{0,0}</string>\n"
                "      <key>spriteSize</key>\n      <string>" + size + "</string>\n"
                "      <key>spriteSourceSize</key>\n      <string>" + size + "</string>\n"
                "      <key>textureRect</key>\n      <string>" +
                StringUtils::format("{{%d,%d},{%d,%d}}", slot.x, slot.y, slot.w, slot.h) + "</string>\n"
                "      <key>textureRotated</key>\n      <false/>\n    </dict>\n";
    }
    text += "  </dict>\n  <key>metadata</key>\n  <dict>\n"
            "    <key>format</key>\n    <integer>3</integer>\n"
            "    <key>pixelFormat</key>\n    <string>RGBA8888</string>\n"
            "    <key>premultiplyAlpha</key>\n    <false/>\n"
            "    <key>realTextureFileName</key>\n    <string>" + pngName + "</string>\n"
            "    <key>textureFileName</key>\n    <string>" + pngName + "</string>\n"
            "    <key>size</key>\n    <string>" + StringUtils::format("{%d,%d}", result.width, result.height) +
            "</string>\n"
            "    <key>bakeScale</key>\n    <real>" + StringUtils::format("%g", IconSheet::BAKE_SCALE) + "</real>\n"
            "    <key>sourceHash</key>\n    <string>" + ProgressionIcons::catalogHash() + "</string>\n"
            "  </dict>\n</dict>\n</plist>\n";
    return text;
}
}  // namespace IconSheetBaker

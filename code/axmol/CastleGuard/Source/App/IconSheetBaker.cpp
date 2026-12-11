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
constexpr int MAX_ATLAS_HEIGHT = 2048;
constexpr int PADDING = 4;     // 格间留白：缩小显示和 mipmap 采样不会串到邻格
constexpr int CLIP_ALPHA = 4;  // 格子最外圈出现高于此值的透明度，说明图标超出了登记的范围

// 货架式排布：按格高从大到小逐行填充。返回图集高度（2 的幂），放不下返回 0。
int layout(std::vector<Slot>& slots)
{
    const auto& entries = IconSheet::entries();
    slots.assign(entries.size(), Slot{});
    std::vector<size_t> order(entries.size());
    std::iota(order.begin(), order.end(), size_t{0});
    const auto size = [&](size_t i) { return IconSheet::cellSize(entries[i]); };
    std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return size(a) > size(b); });

    int x = PADDING, y = PADDING, rowHeight = 0;
    for (const size_t i : order)
    {
        const int cell = size(i);
        if (x + cell + PADDING > ATLAS_WIDTH)
        {
            x = PADDING;
            y += rowHeight + PADDING;
            rowHeight = 0;
        }
        slots[i] = Slot{&entries[i], x, y, cell, cell};
        x += cell + PADDING;
        rowHeight = std::max(rowHeight, cell);
    }
    int height = 1;
    while (height < y + rowHeight + PADDING) height *= 2;
    return height <= MAX_ATLAS_HEIGHT ? height : 0;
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
    std::vector<DrawNode*> art;
    ~Keepalive()
    {
        for (auto* node : art) node->release();
        if (target) target->release();
    }
};
}  // namespace

void bake(std::function<void(Outcome)> done)
{
    auto* director = Director::getInstance();
    Result result;
    result.height = layout(result.slots);
    result.width = ATLAS_WIDTH;
    if (result.height == 0)
    {
        done(Outcome{"icons do not fit in a 1024x2048 atlas", {}});
        return;
    }
    AXLOGI("[IconSheet] baking {} frames into {}x{} (default scale {})", result.slots.size(), result.width,
           result.height, IconSheet::BAKE_SCALE);

    auto keep = std::make_shared<Keepalive>();
    keep->target = RenderTexture::create(result.width, result.height, backend::PixelFormat::RGBA8);
    keep->target->retain();
    keep->target->beginWithClear(0, 0, 0, 0);
    for (const auto& slot : result.slots)
    {
        auto* art = DrawNode::create();
        slot.entry->draw(art, Color4F::WHITE);
        art->setScale(IconSheet::bakeScale(*slot.entry));
        // 渲染目标坐标自下而上；图像坐标自上而下，verify 会确认实际读回的行序。
        art->setPosition(Vec2(slot.x + slot.w * 0.5f, result.height - (slot.y + slot.h * 0.5f)));
        art->retain();
        keep->art.push_back(art);
        art->visit(director->getRenderer(), Mat4::IDENTITY, 0);
    }
    keep->target->end();
    keep->target->newImage([keep, result = std::move(result), done = std::move(done)](RefPtr<Image> image) mutable {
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
    });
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

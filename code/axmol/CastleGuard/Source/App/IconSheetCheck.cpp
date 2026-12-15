#include "App/IconSheetCheck.h"

#include "App/IconSheetBaker.h"
#include "UI/ProgressionIcons.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace ax;

namespace
{
constexpr int BAD_DIFF = 24;             // 任一通道相差超过它算色差明显（满分 255）
constexpr float MAX_BAD_RATIO = 0.005f;  // 有内容的像素里，色差明显的比例上限

struct CellResult
{
    std::string frame;
    float badRatio = 0.0f;
    float meanDiff = 0.0f;  // 有内容的像素的平均最大通道色差
    int covered = 0;
};

// 图像的 RGBA 字节，统一成预乘透明度的形式（读回的图像与载入 PNG 的预乘状态可能不同）。
std::vector<uint8_t> premultipliedBytes(Image& image)
{
    std::vector<uint8_t> bytes(image.getData(), image.getData() + image.getDataLen());
    if (!image.hasPremultipliedAlpha())
        for (size_t i = 0; i + 3 < bytes.size(); i += 4)
            for (int c = 0; c < 3; ++c) bytes[i + c] = static_cast<uint8_t>((bytes[i + c] * bytes[i + 3] + 127) / 255);
    return bytes;
}

// 在内存里重新烘焙一遍，与已提交的图集逐像素比较：布局、像素内容都要一致。
// 烘焙走和导出完全相同的流水线，所以同一台机器上应几乎完全相同；
// 不同显卡的光栅化只会在边缘产生很小的差别，由 BAD_DIFF 与 MAX_BAD_RATIO 容忍。
class Checker : public Node
{
public:
    Checker(int firstPage, int endPage) : _pending(firstPage), _endPage(endPage) {}

    void onEnter() override
    {
        Node::onEnter();
        scheduleUpdate();
    }

    void update(float) override
    {
        if (_pending < 0) return;
        const int page = _pending;
        _pending = -1;  // 烘焙与读回是异步的；下一页等读回回调结束后的下一帧再开始
        if (!IconSheet::load(page))
            finish(false, std::string("FAILED: the atlas page could not be loaded: ") + IconSheet::pageInfo(page).name);
        IconSheetBaker::bake(page, [this](IconSheetBaker::Outcome outcome) { compare(std::move(outcome)); });
    }

private:
    [[noreturn]] void finish(bool ok, const std::string& summary)
    {
        AXLOGI("[IconCheck] {}", summary);
        std::fflush(stdout);
        std::fflush(stderr);
        std::_Exit(ok ? 0 : 1);
    }

    void compare(IconSheetBaker::Outcome outcome)
    {
        if (!outcome.error.empty()) finish(false, "FAILED: " + outcome.error);
        auto& fresh = outcome.result;

        RefPtr<Image> committed = new Image();
        committed->release();  // RefPtr 已持有一份引用，抵消 new 的初始引用
        const std::string png = IconSheet::pngPath(fresh.page);
        if (!committed->initWithImageFile(png))
            finish(false, "MISMATCH, re-export the atlas: cannot read " + png);
        if (committed->getWidth() != fresh.width || committed->getHeight() != fresh.height)
            finish(false, "MISMATCH, re-export the atlas: size differs, fresh " + std::to_string(fresh.width) + "x" +
                              std::to_string(fresh.height) + ", committed " + std::to_string(committed->getWidth()) +
                              "x" + std::to_string(committed->getHeight()));

        // 帧在图集里的位置也要与重新排布的结果一致，否则新增、删除或改了图标范围。
        auto* cache = SpriteFrameCache::getInstance();
        for (const auto& slot : fresh.slots)
        {
            auto* frame = cache->getSpriteFrameByName(slot.entry->frame);
            if (!frame)
                finish(false, "MISMATCH, re-export the atlas: frame missing from the atlas: " + slot.entry->frame);
            const Rect rect = frame->getRect();
            if (rect.origin.x != slot.x || rect.origin.y != slot.y || rect.size.width != slot.w ||
                rect.size.height != slot.h)
                finish(false, "MISMATCH, re-export the atlas: frame rect differs: " + slot.entry->frame);
        }

        const auto a = premultipliedBytes(*fresh.image);
        const auto b = premultipliedBytes(*committed);
        for (const auto& slot : fresh.slots)
        {
            CellResult cell;
            cell.frame = slot.entry->frame;
            long long sum = 0;
            int bad = 0;
            for (int y = slot.y; y < slot.y + slot.h; ++y)
                for (int x = slot.x; x < slot.x + slot.w; ++x)
                {
                    const size_t at = (static_cast<size_t>(y) * fresh.width + x) * 4;
                    if (a[at + 3] == 0 && b[at + 3] == 0) continue;
                    int diff = 0;
                    for (int c = 0; c < 4; ++c) diff = std::max(diff, std::abs(a[at + c] - b[at + c]));
                    ++cell.covered;
                    sum += diff;
                    if (diff > BAD_DIFF) ++bad;
                }
            if (cell.covered == 0) finish(false, "FAILED: nothing drawn for " + cell.frame);
            cell.meanDiff = static_cast<float>(sum) / cell.covered;
            cell.badRatio = static_cast<float>(bad) / cell.covered;
            _results.push_back(cell);
        }

        if (fresh.page + 1 < _endPage)
        {
            _pending = fresh.page + 1;
            return;
        }
        auto& results = _results;
        std::sort(results.begin(), results.end(),
                  [](const CellResult& l, const CellResult& r) { return l.badRatio > r.badRatio; });
        double meanSum = 0;
        for (const auto& r : results) meanSum += r.meanDiff;
        for (size_t i = 0; i < std::min<size_t>(5, results.size()); ++i)
            AXLOGI("[IconCheck] worst #{}: {} badRatio={:.4f} meanDiff={:.2f} covered={}", i + 1, results[i].frame,
                   results[i].badRatio, results[i].meanDiff, results[i].covered);
        const bool ok = results.front().badRatio <= MAX_BAD_RATIO;
        finish(ok, (ok ? "OK: " : "MISMATCH, re-export the atlas: ") + std::to_string(results.size()) +
                       " frames, worst badRatio " + std::to_string(results.front().badRatio) +
                       ", average meanDiff " + std::to_string(meanSum / results.size()) + ", catalog " +
                       ProgressionIcons::catalogHash());
    }

    int _pending;  // 下一个要检查的页；-1 表示正在烘焙
    int _endPage;
    std::vector<CellResult> _results;  // 各页累计
};
}  // namespace

namespace IconSheetCheck
{
Scene* createSceneIfRequested()
{
    const char* flag = std::getenv("CG_CHECK_UI_ICONS");
    if (!flag || !*flag) return nullptr;
    int firstPage = 0;
    int endPage = IconSheet::PAGE_COUNT;
    for (int page = 0; page < IconSheet::PAGE_COUNT; ++page)
    {
        if (std::string_view(flag) != IconSheet::pageInfo(page).name) continue;
        firstPage = page;
        endPage = page + 1;
        break;
    }
    auto* scene = Scene::create();
    auto* checker = new Checker(firstPage, endPage);
    checker->init();
    checker->autorelease();
    scene->addChild(checker);
    return scene;
}
}  // namespace IconSheetCheck

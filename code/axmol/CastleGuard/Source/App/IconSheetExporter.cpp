#include "App/IconSheetExporter.h"

#include "App/IconSheetBaker.h"
#include "UI/ProgressionIcons.h"

#include <cstdio>
#include <cstdlib>

using namespace ax;

namespace
{
class Exporter : public Node
{
public:
    explicit Exporter(std::string directory) : _directory(std::move(directory)) {}

    void onEnter() override
    {
        Node::onEnter();
        scheduleUpdate();
    }

    void update(float) override
    {
        if (_pending < 0) return;
        const int page = _pending;
        _pending = -1;  // 烘焙与读回是异步的，期间不重复开始；下一页等读回回调结束后的下一帧再开始
        bakePage(page);
    }

private:
    [[noreturn]] void fail(const std::string& reason)
    {
        AXLOGE("[IconSheet] EXPORT FAILED: {}", reason);
        std::fflush(stdout);
        std::fflush(stderr);
        std::_Exit(1);
    }

    // 各页依次烘焙、写出（渲染目标和读回是异步的，一页完成后再开始下一页）。
    void bakePage(int page)
    {
        IconSheetBaker::bake(page, [this](IconSheetBaker::Outcome outcome) { write(std::move(outcome)); });
    }

    void write(IconSheetBaker::Outcome outcome)
    {
        if (!outcome.error.empty()) fail(outcome.error);
        auto& result = outcome.result;
        // PNG 存非预乘格式，与其他工具和引擎载入时的预期一致。
        if (result.image->hasPremultipliedAlpha()) result.image->reversePremultipliedAlpha();

        const std::string name = IconSheet::pageInfo(result.page).name;
        const std::string png = _directory + "/" + name + ".png";
        const std::string plist = _directory + "/" + name + ".plist";
        auto* files = FileUtils::getInstance();
        if (!files->isDirectoryExist(_directory) && !files->createDirectories(_directory))
            fail("cannot create output directory " + _directory);
        if (!result.image->saveToFile(png, false)) fail("cannot write " + png);
        if (!files->writeStringToFile(IconSheetBaker::plistText(result, name + ".png"), plist))
            fail("cannot write " + plist);
        AXLOGI("[IconSheet] exported page {}: {} frames, {}x{}, rows flipped: {}, sourceHash {}", name,
               result.slots.size(), result.width, result.height, result.flipped ? "yes" : "no",
               ProgressionIcons::catalogHash());
        AXLOGI("[IconSheet] wrote {} and {}", png, plist);
        if (result.page + 1 < IconSheet::PAGE_COUNT)
        {
            _pending = result.page + 1;
            return;
        }
        _director->end();
    }

    std::string _directory;
    int _pending = 0;  // 下一个要烘焙的页；-1 表示正在烘焙
};
}  // namespace

namespace IconSheetExporter
{
Scene* createSceneIfRequested()
{
    const char* directory = std::getenv("CG_EXPORT_UI_ICONS");
    if (!directory || !*directory) return nullptr;
    auto* scene = Scene::create();
    auto* exporter = new Exporter(directory);
    exporter->init();
    exporter->autorelease();
    scene->addChild(exporter);
    return scene;
}
}  // namespace IconSheetExporter

#pragma once

#include "UI/IconSheet.h"
#include "axmol.h"

#include <functional>
#include <string>
#include <vector>

// 图标图集的烘焙流水线：把 IconSheet 登记的矢量图标按页排进图并读回像素（每页一张纹理）。
// 导出器（写文件）和检查器（与已提交的图集比较）共用它，保证两者按同一方式烘焙。
namespace IconSheetBaker
{
// 一个图标在图集中的位置。x、y 是内容区左上角（图像坐标，自上而下），w、h 是内容区像素大小。
struct Slot
{
    const IconSheet::Entry* entry = nullptr;
    int x = 0, y = 0, w = 0, h = 0;
};

struct Result
{
    int page = 0;
    int width = 0, height = 0;
    std::vector<Slot> slots;       // 与 IconSheet::entriesOfPage(page) 顺序一致
    ax::RefPtr<ax::Image> image;   // 引擎读回的格式（预乘透明度），行序自上而下，已通过逐格校验
    bool flipped = false;          // 读回的行序与预期相反，已翻转
};

struct Outcome
{
    std::string error;  // 非空表示失败，result 无效
    Result result;
};

// 排布并烘焙某一页的全部图标。必须在渲染循环里调用（例如场景的 update）；读回完成后回调。
void bake(int page, std::function<void(Outcome)> done);

// 把排布写成 TexturePacker 格式 3 的 plist；帧顺序固定，重复导出不产生无谓的差异。
std::string plistText(const Result& result, const std::string& pngName);
}  // namespace IconSheetBaker

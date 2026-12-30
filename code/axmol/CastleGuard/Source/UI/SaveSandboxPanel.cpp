#include "UI/SaveSandboxPanel.h"

#if CG_DEBUG_TOOLS
#include "Campaign/CampaignCatalog.h"
#include "ImGui/ImGuiPresenter.h"
#include "UI/WatchReview.h"
#include <algorithm>

namespace
{
const char* gateName(Attendance gate)
{
    switch (gate)
    {
    case Attendance::Tutorial: return "教学须亲征";
    case Attendance::Story: return "剧情须亲征";
    case Attendance::Boss: return "首领须亲征";
    default: return "无亲征限制";
    }
}
constexpr auto popup = "确认存档操作";
}

SaveSandboxPanel::Request SaveSandboxPanel::draw(const GameData& data, int backupStage, const char* feedback)
{
    const auto& p = data.tower();
    const auto& wallet = data.economy();
    const int next = data.nextStage();
    ImGui::Text("第 %d 关 · %s    金币 %d    水晶 %d", next, gateName(data.attendanceAt(next)),
                wallet.totalCoins(), wallet.totalCrystals());
    const bool busy = !data.debugSaveIdle();
    auto ask = [&](Action action, int value = 0) {
        _pending = {action, value};
        ImGui::OpenPopup(popup);
    };
    Request request;
    ImGui::BeginDisabled(busy);
    if (ImGui::Button("备份当前档"))
    {
        if (backupStage) ask(Action::Backup);
        else request = {Action::Backup};
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(!backupStage);
    if (ImGui::Button("恢复备份...")) ask(Action::Restore);
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(.62f,.21f,.15f,1.f));
    if (ImGui::Button("清空存档...")) ask(Action::Reset);
    ImGui::PopStyleColor();
    if (backupStage) ImGui::TextDisabled("已备份第 %d 关 · 退出游戏后备份失效", backupStage);
    else ImGui::TextDisabled("备份只在本次运行有效，清档前请先备份。");
    if (*feedback) ImGui::TextWrapped("%s", feedback);
    if (busy) ImGui::TextWrapped("请先结束本局、召回守军或确认战报，再备份和调整。");

    ImGui::BeginDisabled(busy);
    if (ImGui::Button("重看引导")) ask(Action::ReplayGuide);
    ImGui::SameLine();
    if (ImGui::Button("跳过引导")) ask(Action::SkipGuide);
    ImGui::SameLine();
    ImGui::TextDisabled("仍须亲征教学关");

    ImGui::SeparatorText("定位下一关");
    const int count = int(CampaignCatalog::shared().campaign().levels().size());
    for (int stage : {6, 14, 17, 24, 25, 50})
    {
        if (stage > count) continue;
        if (ImGui::Button(std::to_string(stage).c_str(), ImVec2(43, 0))) _stage = stage;
        ImGui::SameLine();
    }
    ImGui::NewLine();
    ImGui::SetNextItemWidth(140);
    ImGui::InputInt("##stage", &_stage);
    _stage = std::clamp(_stage, 1, std::max(1, count));
    ImGui::SameLine();
    if (ImGui::Button("设为下一关...")) ask(Action::Stage, _stage);
    ImGui::SameLine();
    ImGui::TextDisabled("%s", gateName(data.attendanceAt(_stage)));

    ImGui::SeparatorText("离线守城");
    ImGui::Text("自动机 %s · 战斗记录 %d · 离线记录 %d", watch_review::material(p.machine.tier),
                int(p.history.entries().size()), int(p.journal.entries().size()));
    const int limit = p.offlineMinutes() + 5;
    ImGui::TextDisabled("离线出征上限 %d 分钟，达到后回城坚守。", p.offlineMinutes());
    _minutes = std::clamp(_minutes, 1, limit);
    ImGui::SetNextItemWidth(160);
    ImGui::SliderInt("##minutes", &_minutes, 1, limit, "%d 分钟", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SameLine();
    if (ImGui::Button("模拟离线推进...")) ask(Action::Offline, _minutes);
    if (!p.machine.tier) ImGui::TextDisabled("请先在守誓钟楼装配自动机。");
    else ImGui::TextDisabled("遵守守城限制，按真实战果结算。");
    ImGui::EndDisabled();
    return request.action == Action::None ? confirm(backupStage) : request;
}

SaveSandboxPanel::Request SaveSandboxPanel::confirm(int backupStage)
{
    if (!ImGui::BeginPopupModal(popup, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return {};
    switch (_pending.action)
    {
    case Action::Backup:
        ImGui::Text("用当前进度覆盖第 %d 关的临时备份？", backupStage);
        break;
    case Action::Restore:
        ImGui::Text("恢复到第 %d 关的备份？\n之后的进度和本局收益将丢失。", backupStage);
        break;
    case Action::Reset:
        ImGui::TextUnformatted("清空当前存档，回到第 1 关？\n资源、养成、钟楼、战报和\n引导将重置。本局和在途物资一并丢弃。");
        ImGui::TextDisabled("%s", backupStage ? "保留临时备份，退出游戏后失效。" : "当前没有备份，清空后无法撤销。");
        break;
    case Action::Stage:
        ImGui::Text("将第 %d 关设为下一关？\n此前关卡标为已通关、已领奖，\n本关及后续标为未通关。\n保留养成和战报，不发放奖励。", _pending.value);
        break;
    case Action::Offline:
        ImGui::Text("派遣守军模拟离线 %d 分钟？\n战损和收益写入当前存档。\n归来时仍在守城可手动召回。", _pending.value);
        break;
    case Action::ReplayGuide: ImGui::TextUnformatted("重置引导记录并按当前进度重新提示？"); break;
    case Action::SkipGuide: ImGui::TextUnformatted("跳过所有引导提示？亲征限制不变。"); break;
    default: break;
    }
    Request result;
    if (ImGui::Button("取消", ImVec2(105, 0))) ImGui::CloseCurrentPopup();
    ImGui::SetItemDefaultFocus();
    ImGui::SameLine();
    if (ImGui::Button(_pending.action == Action::Reset ? "确认清空" : "确认", ImVec2(105, 0)))
    {
        result = _pending;
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
    return result;
}
#endif

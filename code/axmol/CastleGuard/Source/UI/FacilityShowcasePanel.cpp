#include "UI/FacilityShowcasePanel.h"

#if CG_DEBUG_TOOLS

#include "ImGui/ImGuiPresenter.h"
#include "Scene/WallFacilitySlots.h"
#include "UI/CastleDefenseView.h"
#include "UI/WallFacilityView.h"

#include <algorithm>
#include <string>

namespace
{
constexpr float FOLLOW_GAME = -1.0f;
// 与 Content/config/upgrades.json 里 lava_moat 各级的 lava_width 一致；改了配置要同步这里。
constexpr float LAVA_LEVELS[] = {40.0f, 80.0f, 120.0f};
constexpr float LAVA_MAX = 300.0f;  // upgrade-attributes.json 里 lava_width 的上限

bool isRuneTower(wall_facility::Kind kind)
{
    return kind == wall_facility::Kind::RuneTower || kind == wall_facility::Kind::RuneTowerReinforced;
}
}  // namespace

void FacilityShowcasePanel::bind(WallFacilityView* facilities, CastleDefenseView* defense)
{
    _facilities = facilities;
    _defense = defense;
}

void FacilityShowcasePanel::draw()
{
    if (!_facilities || !_defense) return;
    ImGui::TextWrapped("只改画面，不改战斗规则：魔法塔不会开火，熔岩不会伤敌。城墙在主城和战斗画面里都看得见，熔岩在战斗画面里。");
    if (ImGui::Button("全部摆出")) showAll();
    ImGui::SameLine();
    if (ImGui::Button("恢复游戏状态")) restoreGame();
    ImGui::SameLine();
    if (ImGui::Button("全部清空")) clearAll();
    ImGui::TextDisabled("全部摆出：六个挂点各放一种，熔岩 3 级。");

    drawSlots();
    drawLava();
}

void FacilityShowcasePanel::showAll()
{
    for (const auto& placement : wall_facility::showcase()) _facilities->place(placement.slot, placement.kind);
    setLava(LAVA_LEVELS[2]);
}

void FacilityShowcasePanel::restoreGame()
{
    for (int i = 0; i < wall_facility::SLOT_COUNT; ++i)
        _facilities->place(wall_facility::slotAt(i), wall_facility::Kind::None);
    for (const auto& dressing : wall_facility::defaultDressing()) _facilities->place(dressing.slot, dressing.kind);
    _defense->showGameFacilities();
    _lavaWidth = FOLLOW_GAME;
}

void FacilityShowcasePanel::clearAll()
{
    for (int i = 0; i < wall_facility::SLOT_COUNT; ++i)
        _facilities->place(wall_facility::slotAt(i), wall_facility::Kind::None);
    setLava(0.0f);
}

void FacilityShowcasePanel::drawSlots()
{
    ImGui::SeparatorText("城墙设施");
    for (int i = 0; i < wall_facility::SLOT_COUNT; ++i)
    {
        const auto slot = wall_facility::slotAt(i);
        const auto current = _facilities->kindAt(slot);
        ImGui::PushID(i);
        if (ImGui::BeginCombo(wall_facility::info(slot).name, wall_facility::info(current).name))
        {
            for (int k = 0; k < wall_facility::KIND_COUNT; ++k)
            {
                const auto kind = wall_facility::kindAt(k);
                if (!wall_facility::allows(slot, kind)) continue;
                std::string label = wall_facility::info(kind).name;
                if (isRuneTower(kind)) label += "（仅外观）";
                if (ImGui::Selectable(label.c_str(), kind == current)) _facilities->place(slot, kind);
            }
            ImGui::EndCombo();
        }
        ImGui::PopID();
    }
}

void FacilityShowcasePanel::drawLava()
{
    ImGui::SeparatorText("熔岩带");
    if (ImGui::RadioButton("跟随游戏", _lavaWidth < 0.0f)) setLava(FOLLOW_GAME);
    ImGui::SameLine();
    if (ImGui::RadioButton("无", _lavaWidth == 0.0f)) setLava(0.0f);
    for (int level = 0; level < 3; ++level)
    {
        ImGui::SameLine();
        const std::string label = std::to_string(level + 1) + "级 " + std::to_string(static_cast<int>(LAVA_LEVELS[level]));
        if (ImGui::RadioButton(label.c_str(), _lavaWidth == LAVA_LEVELS[level])) setLava(LAVA_LEVELS[level]);
    }
    float width = std::max(_lavaWidth, 0.0f);
    if (ImGui::SliderFloat("自定义宽度", &width, 0.0f, LAVA_MAX, "%.0f")) setLava(width);
}

void FacilityShowcasePanel::setLava(float width)
{
    _lavaWidth = width < 0.0f ? FOLLOW_GAME : width;
    _defense->previewLava(_lavaWidth);
}

#endif

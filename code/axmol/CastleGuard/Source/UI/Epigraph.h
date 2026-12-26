#pragma once

#include "axmol.h"
#include <string_view>

// 题记只是一行页边小字。随纸页或面板调墨色，不绘制底板。
class Epigraph final : public ax::Node
{
public:
    enum class Surface { Panel, Paper };
    CREATE_FUNC(Epigraph);
    static std::string plain(std::string_view raw);
    void layout(std::string_view text, float width, Surface surface = Surface::Panel);

private:
    bool init() override;
    ax::Label* _line = nullptr;
};

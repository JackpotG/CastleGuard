#pragma once

#include "UI/SaveSandboxPanel.h"

#if CG_DEBUG_TOOLS
#include "Progression/PlayerSaveStore.h"
#include <optional>

class GuideDirector;

// 存档与教学分开持久化，验收时一起备份。只在本次开发会话持有一份。
class SandboxSaves
{
public:
    void draw(const GameData& data);
    bool apply(GameData& data, GuideDirector& guide);

private:
    struct Backup
    {
        PlayerSaveSnapshot player;
        int lessons, stage;
    };
    std::optional<Backup> _backup;
    SaveSandboxPanel _panel;
    SaveSandboxPanel::Request _request;
    std::string _feedback;
};
#endif

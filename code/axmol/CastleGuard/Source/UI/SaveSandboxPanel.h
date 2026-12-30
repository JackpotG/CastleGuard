#pragma once

#include "Progression/GameData.h"

#if CG_DEBUG_TOOLS
class SaveSandboxPanel
{
public:
    enum class Action { None, Backup, Restore, Reset, Stage, Offline, ReplayGuide, SkipGuide };
    struct Request
    {
        Action action = Action::None;
        int value = 0;
    };

    Request draw(const GameData& data, int backupStage, const char* feedback);

private:
    Request confirm(int backupStage);
    Request _pending;
    int _stage = 14;
    int _minutes = 5;
};
#endif

#include "Scene/SandboxSaves.h"

#if CG_DEBUG_TOOLS
#include "Scene/GuideDirector.h"
#include <chrono>
#include <utility>

void SandboxSaves::draw(const GameData& data)
{
    _request = _panel.draw(data, _backup ? _backup->stage : 0, _feedback.c_str());
}

// 在下一次场景更新时消费一次。返回 true 表示需要从存档重新进入游戏。
bool SandboxSaves::apply(GameData& data, GuideDirector& guide)
{
    using Action = SaveSandboxPanel::Action;
    if (_request.action == Action::None) return false;
    const auto request = std::exchange(_request, {});
    if (request.action != Action::Reset && request.action != Action::Restore && !data.debugSaveIdle())
    {
        _feedback = "当前仍在战斗或有未读战报，未修改。";
        return false;
    }
    switch (request.action)
    {
    case Action::Backup:
        _backup = Backup{data.debugBackup(), guide.completedLessons(), data.nextStage()};
        _feedback = "已备份玩家进度和教学记录。";
        return false;
    case Action::Reset:
        data.debugResetPlayerData();
        guide.reset();
        _feedback = "已清空，恢复新档。";
        break;
    case Action::Restore:
        if (!_backup) return false;
        data.debugRestore(_backup->player);
        guide.reset(_backup->lessons);
        _feedback = "已恢复备份，可重复对照。";
        break;
    case Action::Stage:
        if (!data.debugSetNextStage(request.value)) return false;
        _feedback = "已定位，亲征要求以关卡设置为准。";
        break;
    case Action::ReplayGuide:
    case Action::SkipGuide:
        guide.reset(request.action == Action::ReplayGuide ? 0 : GuideProgress::all);
        _feedback = "已更新教学提示，亲征限制不变。";
        break;
    case Action::Offline:
    {
        // 只向前移出发时刻。重进场景后走真实的离线补算、战损、求援和战报流程。
        using namespace std::chrono;
        const auto start = system_clock::now() - minutes(request.value);
        if (!data.dispatch(oath::Order::Advance, duration_cast<milliseconds>(start.time_since_epoch()).count()))
        {
            _feedback = "未出发。请检查自动机、亲征要求、待领奖励和关卡进度。";
            return false;
        }
        _feedback = "已发起离线推进，战果见钟楼战报。";
        break;
    }
    default: return false;
    }
    AXLOGI("[Progression][Sandbox] {} next={}", _feedback, data.nextStage());
    return true;
}
#endif

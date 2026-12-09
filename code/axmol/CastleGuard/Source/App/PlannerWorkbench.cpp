#include "App/PlannerWorkbench.h"

#if CG_DEBUG_TOOLS
#include "axmol.h"

namespace planner_workbench
{
bool supported()
{
    return AX_TARGET_PLATFORM == AX_PLATFORM_MAC;
}

std::string open()
{
#if AX_TARGET_PLATFORM == AX_PLATFORM_MAC
    const std::string root = CG_PLANNER_PROJECT_ROOT;
    const std::string app = root + "/游戏策划配置.app";
    const std::string script = root + "/游戏策划配置.command";
    auto* files = ax::FileUtils::getInstance();
    const bool appReady = files->isFileExist(app + "/Contents/MacOS/CastleGuardPlanner");
    const std::string target = appReady ? app : script;
    if (!appReady && !files->isFileExist(script))
    {
        AXLOGW("[PlannerWorkbench] launcher not found: {}", root);
        return "找不到策划配置入口，请在当前仓库重新构建游戏。";
    }

    // Encode Chinese, spaces and reserved characters without treating path separators as data.
    std::string encoded = ax::utils::urlEncode(target);
    for (size_t at = 0; (at = encoded.find("%2F", at)) != std::string::npos; ++at)
        encoded.replace(at, 3, "/");
    const std::string url = ax::utils::filePathToUrl(std::move(encoded));
    if (!ax::Application::getInstance()->openURL(url))
    {
        AXLOGW("[PlannerWorkbench] system open failed: {}", target);
        return "打开失败，请从仓库双击“游戏策划配置.command”。";
    }
    AXLOGI("[PlannerWorkbench] opened {}: {}", appReady ? "app" : "bootstrap script", target);
    return appReady ? "已打开策划配置工作台。" : "正在生成并打开工作台，请查看启动窗口。";
#else
    AXLOGW("[PlannerWorkbench] native planner is only available on macOS");
    return "此入口用于macOS桌面版；其他平台请使用浏览器配置工具。";
#endif
}
}
#endif

#pragma once

#if CG_DEBUG_TOOLS
#include <string>

// Desktop tool launching belongs to the app layer; ImGui only displays the result.
namespace planner_workbench
{
bool supported();
std::string open();
}
#endif

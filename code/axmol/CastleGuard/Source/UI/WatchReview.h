#pragma once

#include "Oath/WatchHistory.h"

// 钟楼与本场结算共用同一份战果文案。这里只读已结算的记录，不重新运行战斗。
namespace watch_review
{
const char* priority(oath::Policy policy);
const char* material(int tier);
std::string summary(const oath::WatchEntry& entry);
}

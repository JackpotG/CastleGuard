#pragma once

#include "rapidjson/document.h"

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// 通关评级：每关最多三颗星，每颗星是一组条件（全部满足才拿到）。
// 全局默认在 Content/config/ratings.json，关卡可在 waves.json 的 rating 里改第二、第三颗星。
// 这里不依赖 Axmol，策划工具 rating_schema.py 镜像同一组 id 和范围，由测试互相对照。

inline constexpr int STAR_COUNT = 3;
inline constexpr int STAR_NAME_LIMIT = 6;       // 星名最多 6 个字
inline constexpr int STAR_CONDITION_LIMIT = 4;  // 每颗星最多 4 条条件
inline constexpr int STAR_WALL_MIN = 1;         // wallAtLeast 的取值范围（百分比）
inline constexpr int STAR_WALL_MAX = 100;
inline constexpr int STAR_LEAKS_MAX = 99;       // leaksAtMost 的上限
inline constexpr int STAR_VOLLEYS_MAX = 9;      // bossVolleysAtMost 的上限

enum class StarCondition
{
    Clear,              // 通关（只用于第一颗星，没有取值）
    WallAtLeast,        // 城墙剩余不低于 value%
    LeaksAtMost,        // 漏到城墙的快速怪不超过 value 只
    BossVolleysAtMost,  // 首领在完成第 value + 1 轮齐射前被击破，0 即齐射前击破。只有带首领的关卡可用
    Count,
};

std::optional<StarCondition> starConditionFromString(std::string_view value);
std::string_view starConditionId(StarCondition condition);
bool starConditionNeedsValue(StarCondition condition);

struct RatingCondition
{
    StarCondition type = StarCondition::Clear;
    int value = 0;
    bool operator==(const RatingCondition& other) const { return type == other.type && value == other.value; }
};

struct StarSpec
{
    std::string name;
    std::vector<RatingCondition> conditions;
    bool offered = true;  // 关卡关掉这颗星时为 false，不判定也不显示
};
using StarPlan = std::array<StarSpec, STAR_COUNT>;

// 关卡对第二、第三颗星的覆盖。第一颗星固定为通关，不可覆盖。
struct StarOverride
{
    bool off = false;
    std::vector<RatingCondition> conditions;
};

struct LevelRating
{
    std::array<std::optional<StarOverride>, STAR_COUNT> stars;
    bool any() const { return stars[1] || stars[2]; }
};

// ratings.json 的严格加载：任何一项不合法就整份拒绝并保留旧值。文件缺失时用内置默认（与生产配表一致，由测试锁定）。
class RatingConfig
{
public:
    RatingConfig();
    bool loadFromJson(const std::string& json, std::string* error = nullptr);
    const StarPlan& stars() const { return _stars; }
    // 把关卡覆盖叠到全局默认上，得到这一关实际生效的三颗星。
    StarPlan plan(const LevelRating& level) const;
    static RatingConfig& shared();

private:
    StarPlan _stars;
};

// waves.json 里关卡的 rating 字段。没有该字段不是错误。containsBoss 为假时不许使用首领条件。
bool parseLevelRating(const rapidjson::Value& level, bool containsBoss, LevelRating& result, std::string* error);

// 一局结束时用来判定星的事实，由结算处从战报统计里取，判定本身不读任何场景状态。
struct RunFacts
{
    bool victory = false;
    int wall = 0;   // 城墙剩余百分比，向下取整
    int leaks = 0;  // 漏到城墙的快速怪数量
    bool hasBoss = false, bossDefeated = false;
    int bossVolleys = 0;
};

// 返回本局拿到的星，第 i 颗星占第 i 位。失败的一局不拿星。
int judgeStars(const StarPlan& plan, const RunFacts& facts);
int offeredStars(const StarPlan& plan);
// 一颗星的条件缩成一行短语，如“城墙满 · 无漏墙”，结算页和手记共用。
std::string describeStar(const StarSpec& star);

// 存档里每关一条：拿到过的星（永久保留）和历史最好的城墙剩余，后者只用于显示。
struct StarRecord
{
    int mask = 0;
    int bestWall = 0;
    bool operator==(const StarRecord& other) const { return mask == other.mask && bestWall == other.bestWall; }
};

// 一局结算对星的影响。applicable 为假表示这局不评级（失败、非闯关）。
struct StarUpdate
{
    bool applicable = false;
    int offered = 0;  // 这一关设有的星
    int before = 0;   // 结算前已有的星（已通关的关卡视为已有第一颗）
    int earned = 0;   // 本局判定拿到的星
    int total = 0;    // 并入存档后的星
    int bestWall = 0;
    int gained() const { return total & ~before; }
};

// 结算页每颗星的显示内容，只读 StarUpdate 和计划，不另算。
struct StarSlot
{
    enum class State { New, Kept, Missed };
    int index = 0;
    std::string name, hint;
    State state = State::Missed;
};
std::vector<StarSlot> starSlots(const StarPlan& plan, const StarUpdate& update);

// 合并本局结果到存档记录。星只增不减，城墙只记最好的。
StarRecord mergeStars(const StarRecord& before, int earned, int wall);

// 一局结算对星的全部影响：判定、与已有的星合并、最好城墙。before 是结算前已有的星（含已通关隐含的第一颗），
// storedBestWall 是存档里该关记录的最好城墙。失败的一局返回 applicable 为假的空结果。
StarUpdate rateRun(const StarPlan& plan, const RunFacts& facts, int before, int storedBestWall);

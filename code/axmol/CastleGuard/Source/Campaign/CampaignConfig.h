#pragma once

#include "Campaign/LevelModifiers.h"

#include <cstddef>
#include <optional>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

enum class MonsterType
{
    Normal,
    Fast,
    Ranged,
    Shield,
    Bomber,
    Flyer,
    Healer,
    Splitter,
    Rager,
    Ghost,
    Summoner,
    Aegis,
    Boss,
    Buckler,
    Count,
};

// 战斗、守城委托与手记共用分类，不能用枚举顺序推断首领。
constexpr bool isBossMonster(MonsterType type) { return type == MonsterType::Boss; }

std::optional<MonsterType> monsterTypeFromString(std::string_view value);
std::string_view monsterTypeId(MonsterType type);

enum class SpawnPattern
{
    Scatter,
    Row,
    Column,
};

inline constexpr int FORMATION_LANE_COUNT = 12;

struct SpawnGroupConfig
{
    MonsterType type = MonsterType::Normal;
    int count        = 0;
    float interval   = 1.0f;
    float delay      = 0.0f;
    int lane         = -1;
    std::string from = "spawn";
    SpawnPattern pattern = SpawnPattern::Scatter;
    std::vector<MonsterType> types;
    bool useConfiguredSpeed = false;
    float configuredSpeed = 0.0f;
    EliteSpec elite;  // 组内指定数量的精英词缀怪；Boss 组不允许

    MonsterType monsterTypeAt(std::size_t spawnIndex) const
    {
        // 无尽模式增加出怪数时重复已配置的顺序。
        return types.empty() ? type : types[spawnIndex % types.size()];
    }
};

struct WaveConfig
{
    std::string name;
    float restAfter = 3.0f;
    std::vector<SpawnGroupConfig> groups;
};

// Optional absolute values. Missing fields inherit the monster catalog.
struct MonsterStatOverride
{
    std::optional<float> maxHp;
    std::optional<float> speedMultiplier;
    std::optional<float> bodyScale;
    std::optional<int> actionPower;
    std::optional<float> actionInterval;
    std::optional<float> attackRange;
    std::optional<float> knockbackFactor;
    std::optional<int> coinDrop;
};

// 教学和剧情随关卡 ID 保存。首领由实际编队识别，不能被普通关标记覆盖。
enum class Attendance { Free, Tutorial, Story, Boss };

struct LevelConfig
{
    std::string name;
    int clearCrystals = 0;
    std::vector<WaveConfig> waves;
    std::string id;
    std::string chapterId;
    bool locked = false;
    std::map<MonsterType, MonsterStatOverride> monsterOverrides;
    BattleRule rule = BattleRule::None;  // 每关最多一个战场规则，开战前展示

    Attendance presence = Attendance::Free;
    std::set<std::string> bossIds() const;
    Attendance requiredAttendance(const std::set<std::string>& personalBossWins) const;
    int configuredEnemyCount() const;
};

struct ChapterConfig
{
    std::string id;
    std::string name;
};

// v1 levels used their original ordinal. This mapping is also used by save migration.
std::string legacyLevelId(int stage);
bool validCampaignId(std::string_view id);

// 关卡配置的唯一解析入口。场景和自动测试都消费这里的结构，避免两套规则漂移。
class CampaignConfig
{
public:
    bool loadFromJson(const std::string& json, std::string* error = nullptr);
    void useFallback();

    const std::vector<LevelConfig>& levels() const { return _levels; }
    const std::vector<ChapterConfig>& chapters() const { return _chapters; }
    std::vector<std::string> levelIds() const;
    bool empty() const { return _levels.empty(); }

private:
    std::vector<LevelConfig> _levels;
    std::vector<ChapterConfig> _chapters;
};

#include "Campaign/StarRating.h"

#include "Campaign/ConfigJson.h"

#include <algorithm>
#include <cstdio>

using config_json::exactMembers;
using config_json::fail;
using config_json::validText;

namespace
{
constexpr std::string_view CONDITION_IDS[] = {"clear", "wallAtLeast", "leaksAtMost", "bossVolleysAtMost"};
static_assert(sizeof(CONDITION_IDS) / sizeof(CONDITION_IDS[0]) == static_cast<std::size_t>(StarCondition::Count));

bool valueInRange(StarCondition type, int value)
{
    switch (type)
    {
    case StarCondition::WallAtLeast: return value >= STAR_WALL_MIN && value <= STAR_WALL_MAX;
    case StarCondition::LeaksAtMost: return value >= 0 && value <= STAR_LEAKS_MAX;
    case StarCondition::BossVolleysAtMost: return value >= 0 && value <= STAR_VOLLEYS_MAX;
    default: return false;
    }
}

// 一颗星的条件数组。第一颗星必须恰好是通关；其余星不能再写通关，同一类型不能重复。
bool parseConditions(const rapidjson::Value& array, bool firstStar, bool allowBoss, std::vector<RatingCondition>& output,
                     std::string* error)
{
    if (!array.IsArray()) return fail(error, "star conditions must be an array");
    if (array.Empty() || array.Size() > static_cast<rapidjson::SizeType>(STAR_CONDITION_LIMIT))
        return fail(error, "a star needs between 1 and " + std::to_string(STAR_CONDITION_LIMIT) + " conditions");
    std::vector<RatingCondition> parsed;
    for (const auto& entry : array.GetArray())
    {
        if (!entry.IsObject() || !entry.HasMember("type") || !entry["type"].IsString())
            return fail(error, "a star condition needs a type");
        const auto type = starConditionFromString(entry["type"].GetString());
        if (!type) return fail(error, std::string("unknown star condition: ") + entry["type"].GetString());
        const bool valued = starConditionNeedsValue(*type);
        if (!exactMembers(entry, valued ? std::set<std::string>{"type", "value"} : std::set<std::string>{"type"}))
            return fail(error, std::string("star condition has wrong fields: ") + entry["type"].GetString());
        int value = 0;
        if (valued)
        {
            if (!entry["value"].IsInt() || !valueInRange(*type, entry["value"].GetInt()))
                return fail(error, std::string("star condition value is out of range: ") + entry["type"].GetString());
            value = entry["value"].GetInt();
        }
        if ((*type == StarCondition::Clear) != firstStar)
            return fail(error, firstStar ? "the first star must be the clear condition"
                                         : "only the first star may use the clear condition");
        if (*type == StarCondition::BossVolleysAtMost && !allowBoss)
            return fail(error, "boss conditions are only allowed on levels with a boss");
        if (std::any_of(parsed.begin(), parsed.end(), [&](const auto& c) { return c.type == *type; }))
            return fail(error, std::string("a star repeats a condition: ") + entry["type"].GetString());
        parsed.push_back({*type, value});
    }
    if (firstStar && parsed.size() != 1) return fail(error, "the first star must be exactly the clear condition");
    output = std::move(parsed);
    return true;
}

std::string describeCondition(const RatingCondition& condition)
{
    char text[64];
    switch (condition.type)
    {
    case StarCondition::Clear: return "通关";
    case StarCondition::WallAtLeast:
        if (condition.value >= STAR_WALL_MAX) return "城墙满";
        std::snprintf(text, sizeof(text), "城墙 ≥%d%%", condition.value);
        return text;
    case StarCondition::LeaksAtMost:
        if (condition.value == 0) return "无漏墙";
        std::snprintf(text, sizeof(text), "漏墙 ≤%d", condition.value);
        return text;
    case StarCondition::BossVolleysAtMost:
        if (condition.value == 0) return "首领齐射前破";
        std::snprintf(text, sizeof(text), "首领 ≤%d 轮齐射", condition.value);
        return text;
    default: return {};
    }
}

bool satisfied(const RatingCondition& condition, const RunFacts& facts)
{
    switch (condition.type)
    {
    case StarCondition::Clear: return facts.victory;
    case StarCondition::WallAtLeast: return facts.wall >= condition.value;
    case StarCondition::LeaksAtMost: return facts.leaks <= condition.value;
    case StarCondition::BossVolleysAtMost:
        return facts.hasBoss && facts.bossDefeated && facts.bossVolleys <= condition.value;
    default: return false;
    }
}
}  // namespace

std::optional<StarCondition> starConditionFromString(std::string_view value)
{
    for (std::size_t i = 0; i < std::size(CONDITION_IDS); ++i)
        if (CONDITION_IDS[i] == value) return static_cast<StarCondition>(i);
    return std::nullopt;
}

std::string_view starConditionId(StarCondition condition)
{
    const auto index = static_cast<std::size_t>(condition);
    return index < std::size(CONDITION_IDS) ? CONDITION_IDS[index] : std::string_view{};
}

bool starConditionNeedsValue(StarCondition condition) { return condition != StarCondition::Clear; }

RatingConfig::RatingConfig()
{
    // 内置默认与 Content/config/ratings.json 一致，由测试锁定。
    _stars[0] = {"通关", {{StarCondition::Clear, 0}}, true};
    _stars[1] = {"稳固", {{StarCondition::WallAtLeast, 60}}, true};
    _stars[2] = {"完美", {{StarCondition::WallAtLeast, 100}, {StarCondition::LeaksAtMost, 0}}, true};
}

RatingConfig& RatingConfig::shared()
{
    static RatingConfig config;
    return config;
}

bool RatingConfig::loadFromJson(const std::string& json, std::string* error)
{
    rapidjson::Document document;
    document.Parse(json.c_str());
    if (json.empty() || document.HasParseError() || !document.IsObject())
        return fail(error, "ratings config must be a JSON object");
    const bool commented = document.HasMember("_comment");
    if (!exactMembers(document, commented ? std::set<std::string>{"stars", "_comment"} : std::set<std::string>{"stars"}) ||
        (commented && !document["_comment"].IsString()))
        return fail(error, "ratings config must contain exactly stars (and an optional _comment)");
    const auto& stars = document["stars"];
    if (!stars.IsArray() || stars.Size() != static_cast<rapidjson::SizeType>(STAR_COUNT))
        return fail(error, "ratings config needs exactly " + std::to_string(STAR_COUNT) + " stars");

    // 先解析到副本，全部通过才替换，失败时保持原值。
    StarPlan parsed;
    for (int i = 0; i < STAR_COUNT; ++i)
    {
        const auto& star = stars[static_cast<rapidjson::SizeType>(i)];
        const auto label = "star " + std::to_string(i + 1);
        if (!exactMembers(star, {"name", "conditions"}) || !validText(star, "name", STAR_NAME_LIMIT, parsed[i].name))
            return fail(error, "invalid name of " + label);
        std::string detail;
        if (!parseConditions(star["conditions"], i == 0, false, parsed[i].conditions, &detail))
            return fail(error, label + ": " + detail);
    }
    _stars = std::move(parsed);
    if (error) error->clear();
    return true;
}

StarPlan RatingConfig::plan(const LevelRating& level) const
{
    auto result = _stars;
    for (int i = 1; i < STAR_COUNT; ++i)
    {
        const auto& custom = level.stars[i];
        if (!custom) continue;
        if (custom->off) result[i].offered = false;
        else result[i].conditions = custom->conditions;
    }
    return result;
}

bool parseLevelRating(const rapidjson::Value& level, bool containsBoss, LevelRating& result, std::string* error)
{
    if (!level.HasMember("rating"))
    {
        result = {};
        return true;
    }
    const auto& value = level["rating"];
    if (!value.IsObject()) return fail(error, "level rating must be an object");
    LevelRating parsed;
    for (auto it = value.MemberBegin(); it != value.MemberEnd(); ++it)
    {
        const std::string key = it->name.GetString();
        // 第一颗星固定为通关，不可覆盖；键就是星的序号。
        if (key != "2" && key != "3") return fail(error, "level rating may only override star 2 or 3: " + key);
        const auto& entry = it->value;
        StarOverride custom;
        if (entry.IsObject() && exactMembers(entry, {"off"}))
        {
            if (!entry["off"].IsBool() || !entry["off"].GetBool())
                return fail(error, "level rating off must be true: star " + key);
            custom.off = true;
        }
        else if (entry.IsObject() && exactMembers(entry, {"conditions"}))
        {
            std::string detail;
            if (!parseConditions(entry["conditions"], false, containsBoss, custom.conditions, &detail))
                return fail(error, "level rating star " + key + ": " + detail);
        }
        else
            return fail(error, "level rating star " + key + " must be {\"off\":true} or {\"conditions\":[...]}");
        parsed.stars[key == "2" ? 1 : 2] = std::move(custom);
    }
    result = std::move(parsed);
    return true;
}

int judgeStars(const StarPlan& plan, const RunFacts& facts)
{
    if (!facts.victory) return 0;
    int mask = 0;
    for (int i = 0; i < STAR_COUNT; ++i)
    {
        if (!plan[i].offered) continue;
        const bool all = std::all_of(plan[i].conditions.begin(), plan[i].conditions.end(),
                                     [&](const auto& condition) { return satisfied(condition, facts); });
        if (all) mask |= 1 << i;
    }
    return mask;
}

int offeredStars(const StarPlan& plan)
{
    int mask = 0;
    for (int i = 0; i < STAR_COUNT; ++i)
        if (plan[i].offered) mask |= 1 << i;
    return mask;
}

std::string describeStar(const StarSpec& star)
{
    std::string text;
    for (const auto& condition : star.conditions)
    {
        if (!text.empty()) text += " · ";
        text += describeCondition(condition);
    }
    return text;
}

std::vector<StarSlot> starSlots(const StarPlan& plan, const StarUpdate& update)
{
    std::vector<StarSlot> slots;
    if (!update.applicable) return slots;
    for (int i = 0; i < STAR_COUNT; ++i)
    {
        if (!plan[i].offered) continue;
        const int bit = 1 << i;
        StarSlot slot;
        slot.index = i;
        slot.name = plan[i].name;
        slot.hint = describeStar(plan[i]);
        slot.state = (update.gained() & bit) ? StarSlot::State::New
                     : (update.total & bit)  ? StarSlot::State::Kept
                                             : StarSlot::State::Missed;
        slots.push_back(std::move(slot));
    }
    return slots;
}

StarUpdate rateRun(const StarPlan& plan, const RunFacts& facts, int before, int storedBestWall)
{
    StarUpdate update;
    if (!facts.victory) return update;
    update.applicable = true;
    update.offered = offeredStars(plan);
    update.before = before;
    update.earned = judgeStars(plan, facts);
    update.total = before | update.earned;
    update.bestWall = mergeStars({0, storedBestWall}, 0, facts.wall).bestWall;
    return update;
}

StarRecord mergeStars(const StarRecord& before, int earned, int wall)
{
    StarRecord merged = before;
    merged.mask |= earned & ((1 << STAR_COUNT) - 1);
    merged.bestWall = std::max(before.bestWall, std::clamp(wall, 0, 100));
    return merged;
}

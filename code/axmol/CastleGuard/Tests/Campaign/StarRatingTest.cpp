#include "Campaign/CampaignConfig.h"
#include "Campaign/CampaignProgressionModel.h"
#include "Campaign/StarRating.h"

#include "doctest/doctest.h"
#include "rapidjson/document.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace
{
std::string readConfig(const char* name)
{
    const auto path = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path() / "Content/config" / name;
    std::ifstream input(path);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

RunFacts win(int wall, int leaks = 0)
{
    RunFacts facts;
    facts.victory = true;
    facts.wall = wall;
    facts.leaks = leaks;
    return facts;
}

// 一个只有 rating 字段的关卡对象，用来单独测试 parseLevelRating。
bool parseRating(const std::string& json, bool boss, LevelRating& rating, std::string* error = nullptr)
{
    rapidjson::Document document;
    document.Parse(json.c_str());
    REQUIRE_FALSE(document.HasParseError());
    return parseLevelRating(document, boss, rating, error);
}

constexpr const char* TWO_STARS_OFF = R"({"rating":{"2":{"off":true}}})";

std::string withStars(const std::string& starsJson)
{
    return R"({"stars":)" + starsJson + "}";
}

constexpr const char* GOOD_STARS =
    R"([{"name":"通关","conditions":[{"type":"clear"}]},)"
    R"({"name":"稳固","conditions":[{"type":"wallAtLeast","value":60}]},)"
    R"({"name":"完美","conditions":[{"type":"wallAtLeast","value":100},{"type":"leaksAtMost","value":0}]}])";
}  // namespace

TEST_SUITE("StarRating")
{
    TEST_CASE("built-in defaults are exactly the production ratings.json")
    {
        RatingConfig defaults, loaded;
        std::string error;
        REQUIRE_MESSAGE(loaded.loadFromJson(readConfig("ratings.json"), &error), error);
        for (int i = 0; i < STAR_COUNT; ++i)
        {
            CAPTURE(i);
            CHECK(loaded.stars()[i].name == defaults.stars()[i].name);
            CHECK(loaded.stars()[i].conditions == defaults.stars()[i].conditions);
            CHECK(loaded.stars()[i].offered);
        }
    }

    TEST_CASE("a bad file is refused whole and leaves the previous plan untouched")
    {
        RatingConfig config;
        std::string error;
        REQUIRE(config.loadFromJson(withStars(GOOD_STARS), &error));
        const auto before = config.stars();
        const auto refuses = [&](const std::string& json) {
            CAPTURE(json);
            CHECK_FALSE(config.loadFromJson(json, &error));
            CHECK_FALSE(error.empty());
            for (int i = 0; i < STAR_COUNT; ++i)
            {
                CHECK(config.stars()[i].name == before[i].name);
                CHECK(config.stars()[i].conditions == before[i].conditions);
            }
        };
        refuses("");
        refuses("[]");
        refuses("{}");
        refuses(R"({"stars":[],"extra":1})");
        refuses(withStars("[]"));
        refuses(withStars(R"([{"name":"通关","conditions":[{"type":"clear"}]}])"));
        // 第一颗星必须恰好是通关
        refuses(withStars(
            R"([{"name":"通关","conditions":[{"type":"wallAtLeast","value":60}]},)"
            R"({"name":"稳固","conditions":[{"type":"wallAtLeast","value":60}]},)"
            R"({"name":"完美","conditions":[{"type":"wallAtLeast","value":100}]}])"));
        // 第二、三颗星不能再写通关
        refuses(withStars(
            R"([{"name":"通关","conditions":[{"type":"clear"}]},)"
            R"({"name":"稳固","conditions":[{"type":"clear"}]},)"
            R"({"name":"完美","conditions":[{"type":"wallAtLeast","value":100}]}])"));
        // 全局默认不能用首领条件，否则普通关里那颗星永远拿不到
        refuses(withStars(
            R"([{"name":"通关","conditions":[{"type":"clear"}]},)"
            R"({"name":"稳固","conditions":[{"type":"bossVolleysAtMost","value":0}]},)"
            R"({"name":"完美","conditions":[{"type":"wallAtLeast","value":100}]}])"));
    }

    TEST_CASE("names and condition values are checked at their edges")
    {
        const auto build = [](const std::string& name, const std::string& condition) {
            return withStars(R"([{"name":"通关","conditions":[{"type":"clear"}]},{"name":")" + name +
                             R"(","conditions":[)" + condition + R"(]},)"
                             R"({"name":"完美","conditions":[{"type":"wallAtLeast","value":100}]}])");
        };
        RatingConfig config;
        std::string error;
        CHECK(config.loadFromJson(build("六个字的名字啊", R"({"type":"wallAtLeast","value":60})"), &error) == false);  // 7 字
        CHECK(config.loadFromJson(build("六个字的名字", R"({"type":"wallAtLeast","value":60})"), &error));
        CHECK_FALSE(config.loadFromJson(build("", R"({"type":"wallAtLeast","value":60})"), &error));
        CHECK_FALSE(config.loadFromJson(build(" 稳固", R"({"type":"wallAtLeast","value":60})"), &error));
        CHECK_FALSE(config.loadFromJson(build("稳固 ", R"({"type":"wallAtLeast","value":60})"), &error));
        CHECK_FALSE(config.loadFromJson(build("稳\\n固", R"({"type":"wallAtLeast","value":60})"), &error));
        for (const int good : {STAR_WALL_MIN, 50, STAR_WALL_MAX})
            CHECK(config.loadFromJson(build("稳固", R"({"type":"wallAtLeast","value":)" + std::to_string(good) + "}"), &error));
        for (const int bad : {STAR_WALL_MIN - 1, STAR_WALL_MAX + 1, -5})
            CHECK_FALSE(config.loadFromJson(build("稳固", R"({"type":"wallAtLeast","value":)" + std::to_string(bad) + "}"), &error));
        for (const int good : {0, 1, STAR_LEAKS_MAX})
            CHECK(config.loadFromJson(build("稳固", R"({"type":"leaksAtMost","value":)" + std::to_string(good) + "}"), &error));
        for (const int bad : {-1, STAR_LEAKS_MAX + 1})
            CHECK_FALSE(config.loadFromJson(build("稳固", R"({"type":"leaksAtMost","value":)" + std::to_string(bad) + "}"), &error));
        // 取值必须是整数，clear 不能带取值，其他类型必须带
        CHECK_FALSE(config.loadFromJson(build("稳固", R"({"type":"wallAtLeast","value":60.5})"), &error));
        CHECK_FALSE(config.loadFromJson(build("稳固", R"({"type":"wallAtLeast","value":true})"), &error));
        CHECK_FALSE(config.loadFromJson(build("稳固", R"({"type":"wallAtLeast","value":"60"})"), &error));
        CHECK_FALSE(config.loadFromJson(build("稳固", R"({"type":"wallAtLeast"})"), &error));
        CHECK_FALSE(config.loadFromJson(build("稳固", R"({"type":"wallAtLeast","value":60,"extra":1})"), &error));
        CHECK_FALSE(config.loadFromJson(build("稳固", R"({"type":"unknown","value":1})"), &error));
        // 条件数量与重复
        CHECK_FALSE(config.loadFromJson(build("稳固", ""), &error));
        CHECK_FALSE(config.loadFromJson(
            build("稳固", R"({"type":"wallAtLeast","value":60},{"type":"wallAtLeast","value":70})"), &error));
        CHECK(config.loadFromJson(
            build("稳固", R"({"type":"wallAtLeast","value":60},{"type":"leaksAtMost","value":1})"), &error));
    }

    TEST_CASE("a level without rating inherits the global plan and bad overrides are refused")
    {
        LevelRating rating;
        std::string error;
        REQUIRE(parseRating("{}", false, rating));
        CHECK_FALSE(rating.any());
        CHECK(parseRating(R"({"rating":{}})", false, rating));
        CHECK_FALSE(rating.any());

        REQUIRE(parseRating(TWO_STARS_OFF, false, rating));
        REQUIRE(rating.stars[1]);
        CHECK(rating.stars[1]->off);
        CHECK_FALSE(rating.stars[2]);

        REQUIRE(parseRating(R"({"rating":{"3":{"conditions":[{"type":"wallAtLeast","value":80}]}}})", false, rating));
        REQUIRE(rating.stars[2]);
        CHECK_FALSE(rating.stars[2]->off);
        REQUIRE(rating.stars[2]->conditions.size() == 1);
        CHECK(rating.stars[2]->conditions[0] == RatingCondition{StarCondition::WallAtLeast, 80});

        for (const char* bad : {
                 R"({"rating":3})", R"({"rating":[]})", R"({"rating":{"1":{"off":true}}})",
                 R"({"rating":{"4":{"off":true}}})", R"({"rating":{"2":{"off":false}}})",
                 R"({"rating":{"2":{"off":"yes"}}})", R"({"rating":{"2":{"off":true,"conditions":[]}}})",
                 R"({"rating":{"2":{"conditions":[]}}})", R"({"rating":{"2":{}}})", R"({"rating":{"2":true}})",
                 R"({"rating":{"2":{"conditions":[{"type":"clear"}]}}})",
                 R"({"rating":{"2":{"conditions":[{"type":"wallAtLeast","value":0}]}}})"})
        {
            CAPTURE(bad);
            LevelRating untouched;
            untouched.stars[1] = StarOverride{true, {}};
            CHECK_FALSE(parseRating(bad, false, untouched, &error));
            CHECK_FALSE(error.empty());
            CHECK(untouched.stars[1]);  // 失败时不改输出
        }
    }

    TEST_CASE("boss conditions are only legal on levels that have a boss")
    {
        const char* bossRating = R"({"rating":{"3":{"conditions":[{"type":"bossVolleysAtMost","value":0}]}}})";
        LevelRating rating;
        std::string error;
        CHECK_FALSE(parseRating(bossRating, false, rating, &error));
        CHECK(parseRating(bossRating, true, rating, &error));
        for (const int good : {0, 1, STAR_VOLLEYS_MAX})
            CHECK(parseRating(R"({"rating":{"3":{"conditions":[{"type":"bossVolleysAtMost","value":)" +
                                  std::to_string(good) + "}]}}}",
                              true, rating));
        CHECK_FALSE(parseRating(R"({"rating":{"3":{"conditions":[{"type":"bossVolleysAtMost","value":10}]}}})", true,
                                rating));
    }

    TEST_CASE("the campaign loader reads the rating of a level and refuses a boss condition on a boss-free level")
    {
        const auto level = [](const std::string& groupType, const std::string& rating) {
            return R"({"chapters":[{"id":"c1","name":"一"}],"levels":[{"id":"c1-01","chapter":"c1","name":"关","clearCrystals":1,)"
                   R"("waves":[{"name":"波","restAfter":1,"groups":[{"type":")" + groupType +
                   R"(","count":1,"interval":1,"delay":0}]}],"rating":)" + rating + "}]}";
        };
        const std::string bossOnly = R"({"3":{"conditions":[{"type":"bossVolleysAtMost","value":0}]}})";
        CampaignConfig config;
        std::string error;
        CHECK_MESSAGE(config.loadFromJson(level("boss", bossOnly), &error), error);
        REQUIRE(config.levels().size() == 1);
        REQUIRE(config.levels()[0].rating.stars[2]);
        CHECK_FALSE(config.loadFromJson(level("normal", bossOnly), &error));
        CHECK(config.loadFromJson(level("normal", R"({"2":{"off":true}})"), &error));
        CHECK(config.levels()[0].rating.stars[1]->off);
    }

    TEST_CASE("the production waves.json still loads and carries no overrides yet")
    {
        CampaignConfig config;
        std::string error;
        REQUIRE_MESSAGE(config.loadFromJson(readConfig("waves.json"), &error), error);
        for (const auto& level : config.levels())
        {
            CAPTURE(level.id);
            CHECK_FALSE(level.rating.any());
        }
    }

    TEST_CASE("overrides replace or switch off a star on top of the global plan")
    {
        RatingConfig config;
        LevelRating rating;
        rating.stars[1] = StarOverride{true, {}};
        rating.stars[2] = StarOverride{false, {{StarCondition::WallAtLeast, 80}}};
        const auto plan = config.plan(rating);
        CHECK(plan[0].offered);
        CHECK_FALSE(plan[1].offered);
        CHECK(plan[2].offered);
        CHECK(plan[2].name == config.stars()[2].name);  // 名字不随覆盖改变
        REQUIRE(plan[2].conditions.size() == 1);
        CHECK(plan[2].conditions[0].value == 80);
        CHECK(offeredStars(plan) == 0b101);
        // 没有覆盖时与全局一致
        const auto plain = config.plan({});
        CHECK(offeredStars(plain) == 0b111);
        CHECK(plain[1].conditions == config.stars()[1].conditions);
    }

    TEST_CASE("judging: a defeat earns nothing and every condition of a star must hold")
    {
        const RatingConfig config;
        const auto plan = config.plan({});
        CHECK(judgeStars(plan, RunFacts{}) == 0);
        RunFacts lost = win(100);
        lost.victory = false;
        CHECK(judgeStars(plan, lost) == 0);

        CHECK(judgeStars(plan, win(0)) == 0b001);       // 惊险通关只有第一颗
        CHECK(judgeStars(plan, win(59)) == 0b001);      // 阈值前一格
        CHECK(judgeStars(plan, win(60)) == 0b011);      // 恰好达到
        CHECK(judgeStars(plan, win(99)) == 0b011);
        CHECK(judgeStars(plan, win(100)) == 0b111);
        CHECK(judgeStars(plan, win(100, 1)) == 0b011);  // 满墙但有快速怪漏墙：完美需要两条都满足
        CHECK(judgeStars(plan, win(99, 0)) == 0b011);
    }

    TEST_CASE("judging boss conditions needs a boss record that was defeated in time")
    {
        const RatingConfig config;
        LevelRating rating;
        rating.stars[2] = StarOverride{false, {{StarCondition::BossVolleysAtMost, 1}}};
        const auto plan = config.plan(rating);

        RunFacts facts = win(10);
        CHECK(judgeStars(plan, facts) == 0b001);  // 没有首领记录
        facts.hasBoss = true;
        CHECK(judgeStars(plan, facts) == 0b001);  // 首领未破
        facts.bossDefeated = true;
        facts.bossVolleys = 1;
        CHECK(judgeStars(plan, facts) == 0b101);
        facts.bossVolleys = 2;
        CHECK(judgeStars(plan, facts) == 0b001);
        facts.bossVolleys = 0;
        CHECK(judgeStars(plan, facts) == 0b101);
    }

    TEST_CASE("a switched-off star is neither judged nor offered")
    {
        const RatingConfig config;
        LevelRating rating;
        rating.stars[1] = StarOverride{true, {}};
        const auto plan = config.plan(rating);
        CHECK(judgeStars(plan, win(100)) == 0b101);
        CHECK(judgeStars(plan, win(70)) == 0b001);
    }

    TEST_CASE("star text is short and built from the conditions")
    {
        const RatingConfig config;
        CHECK(describeStar(config.stars()[0]) == "通关");
        CHECK(describeStar(config.stars()[1]) == "城墙 ≥60%");
        CHECK(describeStar(config.stars()[2]) == "城墙满 · 无漏墙");
        StarSpec custom{"x", {{StarCondition::LeaksAtMost, 2}, {StarCondition::BossVolleysAtMost, 0}}, true};
        CHECK(describeStar(custom) == "漏墙 ≤2 · 首领齐射前破");
        custom.conditions = {{StarCondition::BossVolleysAtMost, 2}};
        CHECK(describeStar(custom) == "首领 ≤2 轮齐射");
    }

    TEST_CASE("slots separate new, kept and missed stars and skip stars the level does not offer")
    {
        const RatingConfig config;
        auto plan = config.plan({});
        StarUpdate update;
        CHECK(starSlots(plan, update).empty());  // 不适用：失败局或非闯关

        update.applicable = true;
        update.offered = 0b111;
        update.before = 0b001;
        update.earned = 0b011;
        update.total = 0b011;
        auto slots = starSlots(plan, update);
        REQUIRE(slots.size() == 3);
        CHECK(slots[0].state == StarSlot::State::Kept);
        CHECK(slots[1].state == StarSlot::State::New);
        CHECK(slots[2].state == StarSlot::State::Missed);
        CHECK(slots[1].name == "稳固");
        CHECK(slots[2].hint == "城墙满 · 无漏墙");
        CHECK(update.gained() == 0b010);

        // 以前拿过但这局没达到：仍是保留的，不会被撤销
        update.before = 0b111;
        update.earned = 0b001;
        update.total = 0b111;
        slots = starSlots(plan, update);
        for (const auto& slot : slots) CHECK(slot.state == StarSlot::State::Kept);
        CHECK(update.gained() == 0);

        plan[1].offered = false;
        slots = starSlots(plan, update);
        REQUIRE(slots.size() == 2);
        CHECK(slots[0].index == 0);
        CHECK(slots[1].index == 2);
    }

    TEST_CASE("stars only ever increase and the best wall is kept")
    {
        StarRecord record;
        record = mergeStars(record, 0b011, 70);
        CHECK(record.mask == 0b011);
        CHECK(record.bestWall == 70);
        record = mergeStars(record, 0b001, 40);  // 打得更差：什么都不丢
        CHECK(record.mask == 0b011);
        CHECK(record.bestWall == 70);
        record = mergeStars(record, 0b100, 100);
        CHECK(record.mask == 0b111);
        CHECK(record.bestWall == 100);
        CHECK(mergeStars({}, 0b11111, 250).mask == 0b111);  // 越界的位和百分比被截断
        CHECK(mergeStars({}, 0, 250).bestWall == 100);
        CHECK(mergeStars({}, 0, -5).bestWall == 0);
    }

    TEST_CASE("a run is rated against what the level already holds")
    {
        const RatingConfig config;
        const auto plan = config.plan({});

        // 第一次通关，城墙 70%：本局新得第一、二颗
        auto update = rateRun(plan, win(70), 0, 0);
        CHECK(update.applicable);
        CHECK(update.offered == 0b111);
        CHECK(update.before == 0);
        CHECK(update.earned == 0b011);
        CHECK(update.total == 0b011);
        CHECK(update.gained() == 0b011);
        CHECK(update.bestWall == 70);

        // 重打：已有的星保留，只补第三颗；最好城墙只会变高
        update = rateRun(plan, win(100), 0b011, 70);
        CHECK(update.earned == 0b111);
        CHECK(update.gained() == 0b100);
        CHECK(update.bestWall == 100);

        // 重打得更差：不撤销、不新增，最好城墙不降
        update = rateRun(plan, win(10), 0b111, 100);
        CHECK(update.earned == 0b001);
        CHECK(update.total == 0b111);
        CHECK(update.gained() == 0);
        CHECK(update.bestWall == 100);

        // 老档里已通关但没有星记录：before 带着隐含的第一颗，本局只算新补的
        update = rateRun(plan, win(65), 0b001, 0);
        CHECK(update.gained() == 0b010);

        // 失败的一局不评级
        RunFacts lost = win(100);
        lost.victory = false;
        update = rateRun(plan, lost, 0b001, 40);
        CHECK_FALSE(update.applicable);
        CHECK(update.total == 0);
        CHECK(update.bestWall == 0);
    }

    TEST_CASE("progression records stars per stable level id, implies the first star for cleared levels")
    {
        CampaignProgressionModel model({"c1-01", "c1-02", "c1-03"});
        CHECK(model.earnedStars(1) == 0);
        CHECK(model.earnedStars(0) == 0);
        CHECK(model.earnedStars(9) == 0);

        // 先取已有的星再记通关，这样新通关的第一颗星算“本局新得”
        const int before = model.earnedStars(1);
        REQUIRE(model.completeStage(1, false));
        CHECK(before == 0);
        CHECK(model.earnedStars(1) == 0b001);  // 老档没有星记录，已通关至少有第一颗

        const auto record = model.recordStars(1, 0b011, 80);
        CHECK(record.mask == 0b011);
        CHECK(model.earnedStars(1) == 0b011);
        CHECK(model.earnedStars(2) == 0);
        CHECK(model.recordStars(99, 0b111, 100) == StarRecord{});  // 越界不记录
        CHECK(model.state().stars.size() == 1);

        model.setHighestClearedStage(0);  // 调试重置：未通关的关卡不留星
        CHECK(model.earnedStars(1) == 0);
        CHECK(model.state().stars.empty());
    }
}

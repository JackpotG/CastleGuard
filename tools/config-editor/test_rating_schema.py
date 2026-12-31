import copy
import json
import re
import unittest
from pathlib import Path

import rating_schema as schema

ROOT = Path(__file__).resolve().parents[2]
GAME = ROOT / "code/axmol/CastleGuard"
HEADER = (GAME / "Source/Campaign/StarRating.h").read_text(encoding="utf-8")
SOURCE = GAME / "Source/Campaign/StarRating.cpp"
PRODUCTION = json.loads((GAME / "Content/config/ratings.json").read_text(encoding="utf-8"))
LEVELS = json.loads((GAME / "Content/config/waves.json").read_text(encoding="utf-8"))["levels"]


def cpp_constant(name):
    return int(re.search(name + r"\s*=\s*(\d+);", HEADER).group(1))


def cpp_conditions():
    body = re.search(r"enum class StarCondition\s*\{(.*?)\};", HEADER, re.S).group(1)
    body = re.sub(r"//[^\n]*", "", body)
    names = [item.strip() for item in body.split(",") if item.strip()]
    assert names[-1] == "Count"
    return tuple(name[0].lower() + name[1:] for name in names[:-1])


def ratings(mutate=None):
    data = copy.deepcopy(PRODUCTION)
    if mutate:
        mutate(data)
    return data


def boss_level(rating=None):
    level = {"id": "x", "waves": [{"groups": [{"type": "normal", "count": 2}, {"type": "boss", "count": 1}]}]}
    if rating is not None:
        level["rating"] = rating
    return level


def plain_level(rating=None):
    level = {"id": "x", "waves": [{"groups": [{"type": "normal", "count": 2}]}]}
    if rating is not None:
        level["rating"] = rating
    return level


def wall(value):
    return {"type": "wallAtLeast", "value": value}


class RatingSchemaLockTest(unittest.TestCase):
    def test_constants_match_the_game_header(self):
        self.assertEqual(schema.STAR_COUNT, cpp_constant("STAR_COUNT"))
        self.assertEqual(schema.NAME_LIMIT, cpp_constant("STAR_NAME_LIMIT"))
        self.assertEqual(schema.CONDITION_LIMIT, cpp_constant("STAR_CONDITION_LIMIT"))
        self.assertEqual(schema.VALUE_LIMITS["wallAtLeast"], (cpp_constant("STAR_WALL_MIN"), cpp_constant("STAR_WALL_MAX")))
        self.assertEqual(schema.VALUE_LIMITS["leaksAtMost"], (0, cpp_constant("STAR_LEAKS_MAX")))
        self.assertEqual(schema.VALUE_LIMITS["bossVolleysAtMost"], (0, cpp_constant("STAR_VOLLEYS_MAX")))

    def test_condition_ids_match_the_game_enum_in_order(self):
        self.assertEqual(schema.CONDITIONS, cpp_conditions())
        self.assertEqual(set(schema.VALUE_LIMITS), set(schema.CONDITIONS) - {"clear"})

    def test_ids_are_the_strings_the_game_parses_once_its_source_exists(self):
        if not SOURCE.exists():
            self.skipTest("StarRating.cpp is not written yet")
        text = SOURCE.read_text(encoding="utf-8")
        for condition in schema.CONDITIONS:
            self.assertIn(f'"{condition}"', text)

    def test_describe_is_built_from_this_file(self):
        info = schema.describe()
        self.assertEqual(info["starCount"], 3)
        self.assertEqual(info["conditions"], list(schema.CONDITIONS))
        self.assertEqual(info["limits"]["wallAtLeast"], {"min": 1, "max": 100})
        self.assertEqual(info["bossOnly"], ["bossVolleysAtMost"])
        self.assertEqual(info["overridable"], [2, 3])
        self.assertNotIn("clear", info["limits"])


class GlobalRatingsTest(unittest.TestCase):
    def test_production_table_is_legal(self):
        schema.validate_ratings(PRODUCTION)
        self.assertEqual([star["conditions"][0]["type"] for star in PRODUCTION["stars"]],
                         ["clear", "wallAtLeast", "wallAtLeast"])

    def test_comment_is_optional(self):
        data = ratings()
        del data["_comment"]
        schema.validate_ratings(data)

    def test_name_edges(self):
        for good in ("守", "字" * schema.NAME_LIMIT, "x" * schema.NAME_LIMIT):
            schema.validate_ratings(ratings(lambda d: d["stars"][1].update(name=good)))
        for bad in ("", "字" * (schema.NAME_LIMIT + 1), " 稳", "稳 ", "稳\n固", 7, None, ["稳"]):
            with self.assertRaises(ValueError, msg=repr(bad)):
                schema.validate_ratings(ratings(lambda d: d["stars"][1].update(name=bad)))

    def test_star_count_and_shape(self):
        for mutate in (lambda d: d["stars"].pop(), lambda d: d["stars"].append(copy.deepcopy(d["stars"][2])),
                       lambda d: d.update(stars={}), lambda d: d.update(stars=None),
                       lambda d: d.pop("stars"), lambda d: d.update(extra=1), lambda d: d.update(_comment=3),
                       lambda d: d["stars"][1].update(extra=1), lambda d: d["stars"][1].pop("name"),
                       lambda d: d["stars"][1].pop("conditions"), lambda d: d["stars"].__setitem__(1, "x")):
            with self.assertRaises(ValueError):
                schema.validate_ratings(ratings(mutate))
        with self.assertRaises(ValueError):
            schema.validate_ratings([])

    def test_star_one_is_always_clear(self):
        for bad in ([], [wall(60)], [{"type": "clear"}, wall(60)], [{"type": "clear", "value": 1}],
                    [{"type": "clear"}, {"type": "clear"}], "clear", None):
            with self.assertRaises(ValueError, msg=repr(bad)):
                schema.validate_ratings(ratings(lambda d: d["stars"][0].update(conditions=bad)))

    def test_value_edges_for_every_condition(self):
        for kind, (low, high) in schema.VALUE_LIMITS.items():
            if kind in schema.BOSS_ONLY:
                continue
            for good in (low, high):
                schema.validate_ratings(ratings(lambda d: d["stars"][1].update(conditions=[{"type": kind, "value": good}])))
            for bad in (low - 1, high + 1, 1.5, True, False, "3", None, [1]):
                with self.assertRaises(ValueError, msg=f"{kind}={bad!r}"):
                    schema.validate_ratings(ratings(lambda d: d["stars"][1].update(conditions=[{"type": kind, "value": bad}])))

    def test_condition_members(self):
        for bad in ([{"type": "wallAtLeast"}], [{"value": 60}], [{"type": "wallAtLeast", "value": 60, "x": 1}],
                    [{"type": "nonsense", "value": 1}], [{"type": 3, "value": 1}], ["wallAtLeast"], [None]):
            with self.assertRaises(ValueError, msg=repr(bad)):
                schema.validate_ratings(ratings(lambda d: d["stars"][1].update(conditions=bad)))

    def test_stars_two_and_three_need_one_to_limit_distinct_conditions_and_no_clear(self):
        for index in (1, 2):
            with self.assertRaises(ValueError):
                schema.validate_ratings(ratings(lambda d: d["stars"][index].update(conditions=[])))
            with self.assertRaises(ValueError):
                schema.validate_ratings(ratings(lambda d: d["stars"][index].update(conditions=[{"type": "clear"}])))
            with self.assertRaises(ValueError):
                schema.validate_ratings(ratings(lambda d: d["stars"][index].update(conditions=[wall(50), wall(60)])))
            with self.assertRaises(ValueError):
                schema.validate_ratings(ratings(lambda d: d["stars"][index].update(conditions=[wall(50), {"type": "clear"}])))
        full = [wall(60), {"type": "leaksAtMost", "value": 1}]
        self.assertLessEqual(len(full), schema.CONDITION_LIMIT)
        schema.validate_ratings(ratings(lambda d: d["stars"][2].update(conditions=full)))

    def test_boss_condition_is_refused_in_the_global_table(self):
        boss = {"type": "bossVolleysAtMost", "value": 0}
        for index in (1, 2):
            with self.assertRaises(ValueError) as caught:
                schema.validate_ratings(ratings(lambda d: d["stars"][index].update(conditions=[wall(60), boss])))
            self.assertIn("首领", str(caught.exception))
        with self.assertRaises(ValueError):
            schema.validate_ratings(ratings(lambda d: d["stars"][0].update(conditions=[boss])))


class LevelRatingTest(unittest.TestCase):
    def test_a_level_without_rating_is_fine(self):
        schema.validate_level_rating(plain_level())
        schema.validate_level_rating(boss_level())

    def test_empty_rating_is_allowed(self):
        schema.validate_level_rating(plain_level({}))

    def test_off_and_custom_for_stars_two_and_three(self):
        schema.validate_level_rating(plain_level({"2": {"off": True}, "3": {"conditions": [wall(80)]}}))
        schema.validate_level_rating(plain_level({"3": {"off": True}}))
        schema.validate_level_rating(plain_level({"2": {"conditions": [wall(50), {"type": "leaksAtMost", "value": 2}]}}))

    def test_unknown_keys_are_refused_and_star_one_cannot_be_overridden(self):
        for key in ("1", "4", "0", "x", "", 2):
            with self.assertRaises(ValueError, msg=repr(key)):
                schema.validate_level_rating(plain_level({key: {"off": True}}))

    def test_entry_must_be_exactly_off_or_conditions(self):
        for bad in ({"off": True, "conditions": [wall(60)]}, {}, {"off": False}, {"off": 1}, {"off": "yes"},
                    {"conditions": []}, {"conditions": "x"}, {"conditions": None}, {"enabled": True}, "off", None, True):
            with self.assertRaises(ValueError, msg=repr(bad)):
                schema.validate_level_rating(plain_level({"2": bad}))

    def test_rating_itself_must_be_an_object(self):
        for bad in ([], "x", 3, False):
            with self.assertRaises(ValueError):
                schema.validate_level_rating(plain_level(bad))
        with self.assertRaises(ValueError):
            schema.validate_level_rating({**plain_level(), "rating": None})

    def test_level_conditions_follow_the_same_rules(self):
        for bad in ([{"type": "clear"}], [wall(0)], [wall(101)], [wall(60), wall(70)],
                    [{"type": "wallAtLeast", "value": True}], [{"type": "leaksAtMost", "value": -1}],
                    [{"type": "leaksAtMost", "value": 100}], [{"type": "wallAtLeast"}]):
            with self.assertRaises(ValueError, msg=repr(bad)):
                schema.validate_level_rating(plain_level({"3": {"conditions": bad}}))

    def test_a_star_may_combine_every_usable_condition_but_not_exceed_the_limit(self):
        # Only three non-clear types exist, so distinct conditions never reach the limit; the count
        # check still guards the loader's capacity.
        three = [wall(60), {"type": "leaksAtMost", "value": 0}, {"type": "bossVolleysAtMost", "value": 0}]
        self.assertLessEqual(len(three), schema.CONDITION_LIMIT)
        schema.validate_level_rating(boss_level({"3": {"conditions": three}}))
        over = three + [wall(70), wall(80)]
        self.assertGreater(len(over), schema.CONDITION_LIMIT)
        with self.assertRaises(ValueError):
            schema.validate_level_rating(boss_level({"3": {"conditions": over}}))

    def test_boss_condition_needs_a_boss_group(self):
        boss = {"type": "bossVolleysAtMost", "value": 1}
        schema.validate_level_rating(boss_level({"3": {"conditions": [wall(100), boss]}}))
        for value in (0, schema.VALUE_LIMITS["bossVolleysAtMost"][1]):
            schema.validate_level_rating(boss_level({"3": {"conditions": [{"type": "bossVolleysAtMost", "value": value}]}}))
        for value in (-1, schema.VALUE_LIMITS["bossVolleysAtMost"][1] + 1):
            with self.assertRaises(ValueError):
                schema.validate_level_rating(boss_level({"3": {"conditions": [{"type": "bossVolleysAtMost", "value": value}]}}))
        with self.assertRaises(ValueError) as caught:
            schema.validate_level_rating(plain_level({"3": {"conditions": [wall(100), boss]}}))
        self.assertIn("首领", str(caught.exception))
        mixed = {"id": "x", "waves": [{"groups": [{"types": ["normal", "boss"], "count": 2}]}]}
        mixed["rating"] = {"2": {"conditions": [boss]}}
        schema.validate_level_rating(mixed)

    def test_off_on_a_level_without_a_boss_is_fine(self):
        schema.validate_level_rating(plain_level({"2": {"off": True}, "3": {"off": True}}))

    def test_production_levels_are_all_legal(self):
        self.assertGreater(len(LEVELS), 0)
        for level in LEVELS:
            schema.validate_level_rating(level)
        self.assertTrue(any(schema.level_has_boss(level) for level in LEVELS))


if __name__ == "__main__":
    unittest.main()

import copy
import unittest

from campaign_audit import audit_rows, pick_samples, summarize
from campaign_balance import BOW_BUDGET_FRACTIONS
from campaign_generator import generate_chapter, group_kinds
from campaign_service import preview, read_config, regenerate_all, render, review
from test_campaign_generator import anchors, with_chapter

WAVES, MONSTER_DATA, UPGRADES = read_config()
MONSTERS = MONSTER_DATA["monsters"]


def four_chapters():
    data = anchors()
    for index in range(4):
        data["chapters"].append({"id": f"g{index}", "name": f"测试章 {index}",
                                 "generator": {"seed": 40 + index, "levelCount": 50}})
    return regenerate_all(data, MONSTERS)[0]


class AuditTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = four_chapters()
        cls.rows = {route: audit_rows(cls.data, MONSTER_DATA, UPGRADES, route) for route in BOW_BUDGET_FRACTIONS}

    def test_one_row_per_level_with_the_planned_encounter(self):
        for route, rows in self.rows.items():
            with self.subTest(route=route):
                self.assertEqual(len(rows), 300)
                self.assertEqual([row["stage"] for row in rows], list(range(1, 301)))
                self.assertEqual({row["encounter"] for row in rows[100:]}, {"normal", "resource_horde", "boss"})
                self.assertFalse(any(row["generated"] for row in rows[:100]))
                self.assertTrue(all(row["generated"] for row in rows[100:]))

    def test_default_recipe_keeps_relief_levels_comfortable_on_both_routes(self):
        # Calibration guard: the shipped defaults must not trip these two flags before stage 300.
        for route, rows in self.rows.items():
            for row in rows[100:]:
                with self.subTest(route=route, stage=row["stage"]):
                    self.assertNotIn("relief-not-one-shot", row["flags"])
                    self.assertNotIn("queue-spike", row["flags"])
                    self.assertNotIn("stale-stage", row["flags"])
                    self.assertNotIn("encounter-mismatch", row["flags"])

    def test_pressure_stays_near_the_hand_made_bands_and_grows_with_the_player(self):
        rows = self.rows["defensive"]
        hand_bosses = [row["peak_queued_seconds"] for row in rows[:100] if row["encounter"] == "boss"]
        bosses = [row["peak_queued_seconds"] for row in rows[100:] if row["encounter"] == "boss"]
        self.assertLessEqual(max(bosses), max(hand_bosses) * 1.3)
        self.assertGreaterEqual(min(bosses), min(hand_bosses) * 0.5)
        self.assertGreater(rows[-1]["bow_dps"], rows[100]["bow_dps"])

    def test_problem_levels_are_flagged(self):
        data = copy.deepcopy(self.data)
        relief = data["levels"][100]  # stage 101, an introduction stage
        relief["monsterOverrides"] = {kind: {"maxHp": 5000} for wave in relief["waves"] for group in wave["groups"]
                                      for kind in group_kinds(group)}
        data["levels"][101]["generated"]["stage"] = 5
        data["levels"][102]["waves"][0]["groups"].append({"type": "boss", "count": 1, "interval": 3.6, "delay": 0})
        rows = audit_rows(data, MONSTER_DATA, UPGRADES, "defensive")
        self.assertIn("relief-not-one-shot", rows[100]["flags"])
        self.assertIn("queue-spike", rows[100]["flags"])
        self.assertIn("stale-stage", rows[101]["flags"])
        self.assertIn("encounter-mismatch", rows[102]["flags"])
        self.assertEqual(summarize(rows[100:103])["flagged"], 3)

    def test_spot_checks_are_deterministic_and_cover_first_boss_and_hardest(self):
        rows = self.rows["defensive"]
        picks = pick_samples(rows, "g0", 40)
        self.assertEqual(picks, pick_samples(rows, "g0", 40))
        reasons = [pick["reason"] for pick in picks]
        self.assertEqual(reasons[:2], ["first", "first-boss"])
        self.assertIn("hardest", reasons)
        self.assertEqual(picks[0]["id"], "g0-001")
        self.assertEqual(picks[1]["stage"], 110)
        self.assertEqual(len({pick["id"] for pick in picks}), len(picks))
        self.assertLessEqual(len(picks), 4)
        self.assertEqual(pick_samples(rows, "c1", 1), [])


class ServiceTest(unittest.TestCase):
    def test_preview_returns_a_regenerated_copy_with_its_audit(self):
        source = with_chapter(anchors(), "g1", levelCount=20)
        result = preview(source, "g1", MONSTER_DATA, UPGRADES)
        self.assertEqual(len(source["levels"]), 100)
        self.assertEqual(len(result["data"]["levels"]), 120)
        self.assertEqual(len(result["rows"]), 20)
        self.assertEqual(result["summary"]["levels"], 20)
        self.assertEqual(result["report"]["generated"][0], "g1-001")
        self.assertTrue(result["samples"])

    def test_preview_accepts_edited_parameters_without_saving_them_to_the_source(self):
        source = with_chapter(anchors(), "g1", levelCount=10)
        result = preview(source, "g1", MONSTER_DATA, UPGRADES, {"seed": 7, "levelCount": 15})
        self.assertEqual(len(result["rows"]), 15)
        self.assertEqual(source["chapters"][-1]["generator"]["levelCount"], 10)
        self.assertEqual(result["data"]["chapters"][-1]["generator"]["levelCount"], 15)
        with self.assertRaises(ValueError):
            preview(source, "g1", MONSTER_DATA, UPGRADES, {"seed": 7, "levelCount": 0})
        with self.assertRaises(ValueError):
            review(source, "g1", MONSTER_DATA, UPGRADES, "unknown-route")

    def test_review_without_a_generator_has_no_samples_and_rendering_is_canonical(self):
        review_result = review(anchors(), "c1", MONSTER_DATA, UPGRADES)
        self.assertEqual(review_result["samples"], [])
        self.assertEqual(review_result["summary"], {"levels": 0})
        self.assertEqual(len(review_result["rows"]), 50)
        text = render(generate_chapter(with_chapter(anchors(), "g1", levelCount=3), "g1", MONSTERS)[0])
        self.assertTrue(text.endswith("}\n"))
        self.assertIn("第 101 关", text)


class ProductionTest(unittest.TestCase):
    """waves.json as shipped: the baked chapters, the untouched anchors and the schedule."""

    def test_baked_chapters_match_their_generators(self):
        regenerated, reports = regenerate_all(WAVES, MONSTERS)
        self.assertTrue(reports)
        self.assertEqual(regenerated, WAVES, "运行 campaign_service.py --write 重新烘焙，或先把手工改过的关卡锁定")

    def test_anchors_are_locked_and_the_boss_schedule_is_complete(self):
        levels = WAVES["levels"]
        self.assertGreaterEqual(len(levels), 500)
        for level in levels[:100]:
            self.assertTrue(level["locked"], level["id"])
            self.assertNotIn("generated", level)
        bosses = [index + 1 for index, level in enumerate(levels)
                  if any(kind == "boss" for wave in level["waves"] for group in wave["groups"] for kind in group_kinds(group))]
        self.assertEqual(bosses, [25, 50, 75, 100, *range(110, len(levels) + 1, 10)])

    def test_both_routes_stay_free_of_relief_and_backlog_problems(self):
        allowed = {"work-jump"}  # a hard stage after easy ones is by design; the other flags are not
        for route in BOW_BUDGET_FRACTIONS:
            for row in audit_rows(WAVES, MONSTER_DATA, UPGRADES, route):
                with self.subTest(route=route, stage=row["stage"]):
                    self.assertLessEqual(set(row["flags"]), allowed)


if __name__ == "__main__":
    unittest.main()

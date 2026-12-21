import unittest

from campaign_balance import BOW_BUDGET_FRACTIONS, estimate_campaign, group_types, read_tables, monster_stats
from campaign_schedule import encounter_kind


class CampaignBalanceTest(unittest.TestCase):
    def test_boss_schedule_switches_after_stage_one_hundred(self):
        self.assertEqual([stage for stage in range(1, 201) if encounter_kind(stage) == "boss"],
                         [25, 50, 75, 100, *range(110, 201, 10)])
        self.assertEqual(encounter_kind(105), "resource_horde")
        self.assertEqual(encounter_kind(101), "normal")

    def test_relief_stages_reduce_pressure_for_both_growth_routes(self):
        waves, monsters, upgrades = read_tables()
        waves = {**waves, "levels": waves["levels"][:100]}  # the hand-made anchors; generated chapters have their own audit
        for route, fraction in BOW_BUDGET_FRACTIONS.items():
            with self.subTest(route=route):
                rows = estimate_campaign(waves, monsters, upgrades, fraction)
                self.assertEqual(len(rows), 100)
                for index, row in enumerate(rows):
                    stage = row["stage"]
                    resource_horde = encounter_kind(stage) == "resource_horde"
                    level = waves["levels"][index]
                    kinds = [kind for wave in level["waves"] for group in wave["groups"]
                             for kind in group_types(group)]
                    self.assertEqual("boss" in kinds, encounter_kind(stage) == "boss", stage)
                    self.assertLessEqual(row["max_wave_enemies"], 12 if resource_horde else 7, stage)
                    if resource_horde:
                        self.assertEqual(set(kinds), {"normal", "fast"})
                        expected = 24 + 4 * (stage // 5) if stage <= 20 else (
                            40 if stage <= 50 else 44 if stage <= 75 else 48)
                        self.assertEqual(len(kinds), expected)
                        self.assertGreaterEqual(sum(monsters["monsters"][kind]["coinDrop"] for kind in kinds), 40)
                        self.assertLessEqual(row["peak_queued_seconds"], 7, stage)
                        for kind in kinds:
                            hp = monster_stats(kind, level, monsters["monsters"], upgrades["enemyHealthMultiplier"])["maxHp"]
                            self.assertLessEqual(hp, row["arrow"], stage)
                    if stage % 5 in (1, 4):
                        self.assertLessEqual(row["peak_queued_seconds"], 5, stage)
                        level = waves["levels"][index]
                        normal_health = monster_stats("normal", level, monsters["monsters"], upgrades["enemyHealthMultiplier"])["maxHp"]
                        self.assertLessEqual(normal_health, row["arrow"], stage)
                        if index:
                            self.assertLess(row["total_seconds"], rows[index - 1]["total_seconds"], stage)
                self.assertGreater(rows[-1]["bow_dps"], rows[0]["bow_dps"])


if __name__ == "__main__":
    unittest.main()

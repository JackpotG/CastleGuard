import unittest

from campaign_balance import (BOW_BUDGET_FRACTIONS, direct_gold, estimate_campaign, group_types,
                              level_spawns, monster_stats, read_tables)
from campaign_schedule import encounter_kind


class CampaignBalanceTest(unittest.TestCase):
    def test_boss_schedule_switches_after_stage_one_hundred(self):
        self.assertEqual([stage for stage in range(1, 201) if encounter_kind(stage) == "boss"],
                         [25, 50, 75, 100, *range(110, 201, 10)])
        self.assertEqual(encounter_kind(105), "resource_horde")
        self.assertEqual(encounter_kind(101), "normal")

    def test_new_enemies_are_spaced_out_and_practised_before_the_generated_chapters(self):
        waves, monsters, _ = read_tables()
        groups = [level_spawns(level) for level in waves["levels"]]
        first = {}
        for stage, spawns in enumerate(groups, 1):
            for _, _, kind, _ in spawns:
                first.setdefault(kind, stage)
        self.assertEqual(first, {"normal": 1, "fast": 6, "ranged": 11, "buckler": 13, "shield": 17, "ghost": 21,
                                 "boss": 25, "bomber": 31, "flyer": 41, "splitter": 51, "aegis": 61,
                                 "summoner": 71, "healer": 81, "rager": 91})
        self.assertEqual(set(first), set(monsters["monsters"]))
        for kind, stage in first.items():
            if kind in ("normal", "boss", "healer"):
                continue
            opening = [k for wave, _, k, _ in groups[stage - 1] if wave == 0]
            self.assertEqual(opening, [kind], stage)
            self.assertIn(kind, [k for wave, _, k, _ in groups[stage - 1] if wave > 0], stage)
            self.assertIn(kind, [k for _, _, k, _ in groups[stage]], stage)
        self.assertEqual([kind for wave, t, kind, _ in groups[24] if wave == 2 and t < 8], ["boss"])

    def test_practice_formations_support_each_ability(self):
        waves, monsters, upgrades = read_tables()
        levels = waves["levels"]
        shield, archer, _ = levels[17]["waves"][1]["groups"]
        self.assertEqual((shield["type"], archer["type"]), ("shield", "ranged"))
        self.assertEqual(shield["lane"], archer["lane"])
        self.assertLess(shield["delay"], archer["delay"])
        for stage in (81, 82, 83):
            level = levels[stage - 1]
            pack = level["waves"][0 if stage == 81 else 1]["groups"]
            escort, healer, runner = pack[:3]
            self.assertEqual([g["type"] for g in pack[:3]], ["ranged", "healer", "fast"])
            self.assertTrue(all(g["useConfiguredSpeed"] for g in pack[:3]))
            self.assertEqual(healer["configuredSpeed"], runner["configuredSpeed"])
            self.assertLess(runner["delay"], healer["delay"])
            self.assertEqual(abs(healer["lane"] - runner["lane"]), 1)
            self.assertGreater(level["monsterOverrides"]["healer"]["actionPower"], 1)
        for fraction in BOW_BUDGET_FRACTIONS.values():
            rows = estimate_campaign({**waves, "levels": levels[:100]}, monsters, upgrades, fraction)
            for stage in (91, 92, 93):
                self.assertGreater(levels[stage-1]["monsterOverrides"]["rager"]["maxHp"], rows[stage-1]["arrow"])

    def test_teaching_levels_keep_their_direct_gold(self):
        waves, monsters, _ = read_tables()
        gold = [direct_gold(level, monsters["monsters"]) for level in waves["levels"][:10]]
        self.assertEqual(gold, [11, 14, 20, 14, 40, 8, 15, 24, 14, 44])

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
                        self.assertEqual(set(kinds), {"normal"} if stage == 5 else {"normal", "fast"})
                        expected = 24 + 4 * (stage // 5) if stage <= 20 else (
                            40 if stage <= 50 else 44 if stage <= 75 else 48)
                        self.assertEqual(len(kinds), 20 if stage == 5 else expected)
                        self.assertGreaterEqual(direct_gold(level, monsters["monsters"]), 40, stage)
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

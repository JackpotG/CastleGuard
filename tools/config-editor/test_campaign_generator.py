import copy
import json
import unittest

from campaign_generator import (DEFAULTS, LANES, MAX_HP, RECIPE, THEMES, Rng, generate_chapter, generate_level,
                                group_kinds, horde_size, level_id, normalize_generator, theme_for)
from campaign_schedule import encounter_kind
from campaign_schema import MONSTER_TYPES, validate_campaign
from campaign_service import read_config

WAVES, MONSTER_DATA, _ = read_config()
MONSTERS = MONSTER_DATA["monsters"]


def anchors():
    """The hand-made campaign only, whether or not generated chapters have been baked into the file."""
    data = copy.deepcopy(WAVES)
    data["chapters"] = [chapter for chapter in data["chapters"] if "generator" not in chapter]
    data["levels"] = [level for level in data["levels"] if "generated" not in level]
    return data


def with_chapter(data, chapter_id, **generator):
    data = copy.deepcopy(data)
    data["chapters"].append({"id": chapter_id, "name": f"测试章 {chapter_id}",
                             "generator": {"seed": 7, "levelCount": 50, **generator}})
    return data


def assert_loadable(test, level):
    """The rules CampaignConfig.cpp enforces on waves and groups."""
    test.assertTrue(level["waves"])
    for wave in level["waves"]:
        test.assertTrue(wave["name"])
        test.assertGreaterEqual(wave.get("restAfter", 0), 0)
        test.assertTrue(wave["groups"])
        for group in wave["groups"]:
            if "types" in group:
                test.assertNotIn("type", group)
                test.assertNotIn("count", group)
            else:
                test.assertIn(group["type"], MONSTER_TYPES)
                test.assertGreater(group["count"], 0)
            test.assertTrue(set(group_kinds(group)) <= MONSTER_TYPES)
            test.assertGreater(group.get("interval", 1), 0)
            test.assertGreaterEqual(group.get("delay", 0), 0)
            test.assertIn(group.get("from", "spawn"), ("spawn", "left", "right"))
            if group.get("formation", "scatter") != "scatter":
                test.assertEqual(group.get("from", "spawn"), "spawn")
            if group.get("formation") == "row":
                test.assertLessEqual(group["count"], LANES)


class RngTest(unittest.TestCase):
    def test_matches_the_splitmix64_reference_vectors(self):
        rng = Rng()
        self.assertEqual([rng.next_u64() for _ in range(3)],
                         [0xE220A8397B1DCDAF, 0x6E789E6AA1B965F4, 0x06C45D188009454F])

    def test_streams_are_reproducible_and_keys_separate_them(self):
        first = [Rng(5, 2, 9).next_u64() for _ in range(2)]
        self.assertEqual(first, [Rng(5, 2, 9).next_u64() for _ in range(2)])
        self.assertNotEqual(Rng(5, 2, 9).next_u64(), Rng(5, 2, 10).next_u64())
        self.assertNotEqual(Rng(5, 2, 9).next_u64(), Rng(6, 2, 9).next_u64())

    def test_integer_stays_inside_the_inclusive_range(self):
        rng = Rng(1)
        values = {rng.integer(3, 6) for _ in range(400)}
        self.assertEqual(values, {3, 4, 5, 6})
        self.assertEqual(sorted(Rng(2).shuffled(range(10))), list(range(10)))


class ParametersTest(unittest.TestCase):
    def test_defaults_are_filled_in_and_input_is_not_modified(self):
        raw = {"seed": 3, "levelCount": 10, "monsterHp": {"perStage": 0.01}}
        params = normalize_generator(raw)
        self.assertEqual(params["monsterHp"]["perStage"], 0.01)
        self.assertEqual(params["monsterHp"]["bossPerStage"], DEFAULTS["monsterHp"]["bossPerStage"])
        self.assertEqual(params["themes"], list(THEMES))
        self.assertEqual(raw, {"seed": 3, "levelCount": 10, "monsterHp": {"perStage": 0.01}})

    def test_invalid_parameters_are_rejected(self):
        bad = [
            None, [], {"levelCount": 5}, {"seed": 1}, {"seed": True, "levelCount": 5}, {"seed": -1, "levelCount": 5},
            {"seed": 1, "levelCount": 0}, {"seed": 1, "levelCount": 201}, {"seed": 1, "levelCount": 5.5},
            {"seed": 1, "levelCount": 5, "extra": 1}, {"seed": 1, "levelCount": 5, "themes": []},
            {"seed": 1, "levelCount": 5, "themes": ["rift", "rift"]}, {"seed": 1, "levelCount": 5, "themes": ["nope"]},
            {"seed": 1, "levelCount": 5, "waveSize": {"cap": 13}}, {"seed": 1, "levelCount": 5, "waveSize": {"cap": 6.5}},
            {"seed": 1, "levelCount": 5, "waveSize": {"unknown": 1}}, {"seed": 1, "levelCount": 5, "waveSize": []},
            {"seed": 1, "levelCount": 5, "monsterHp": {"relax": 1.5}}, {"seed": 1, "levelCount": 5, "monsterHp": {"challenge": 0.5}},
            {"seed": 1, "levelCount": 5, "monsterHp": {"perStage": float("nan")}},
            {"seed": 1, "levelCount": 5, "spawnInterval": {"base": 0.5, "floor": 0.9}},
            {"seed": 1, "levelCount": 5, "hordeSize": {"start": True}},
        ]
        for raw in bad:
            with self.subTest(raw=raw), self.assertRaises(ValueError):
                normalize_generator(raw)


class GenerationTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.base = anchors()
        cls.data, cls.report = generate_chapter(with_chapter(cls.base, "g1", levelCount=50), "g1", MONSTERS)
        cls.levels = [level for level in cls.data["levels"] if level["chapter"] == "g1"]

    def test_same_input_gives_byte_identical_output(self):
        again, _ = generate_chapter(with_chapter(self.base, "g1", levelCount=50), "g1", MONSTERS)
        self.assertEqual(json.dumps(again, ensure_ascii=False), json.dumps(self.data, ensure_ascii=False))

    def test_seed_changes_the_levels_and_the_input_document_is_untouched(self):
        source = with_chapter(self.base, "g1", seed=8)
        snapshot = json.dumps(source)
        other, _ = generate_chapter(source, "g1", MONSTERS)
        self.assertEqual(json.dumps(source), snapshot)
        self.assertNotEqual(other["levels"][100:], self.data["levels"][100:])

    def test_changing_the_level_count_leaves_earlier_levels_alone(self):
        shorter, _ = generate_chapter(with_chapter(self.base, "g1", levelCount=30), "g1", MONSTERS)
        self.assertEqual(shorter["levels"][100:130], self.data["levels"][100:130])
        self.assertEqual(len(shorter["levels"]), 130)

    def test_levels_follow_the_campaign_schedule_and_pass_validation(self):
        validate_campaign(self.data)
        self.assertEqual(self.data["levels"][:100], self.base["levels"])
        self.assertEqual(self.report["firstStage"], 101)
        self.assertEqual(len(self.levels), 50)
        for ordinal, level in enumerate(self.levels, 1):
            stage = 100 + ordinal
            kind = encounter_kind(stage)
            with self.subTest(stage=stage):
                self.assertEqual(level["id"], level_id("g1", ordinal))
                self.assertFalse(level["locked"])
                self.assertEqual(level["generated"], {"seed": 7, "recipe": RECIPE, "stage": stage})
                self.assertIn(f"第 {stage} 关", level["name"])
                kinds = {kind for wave in level["waves"] for group in wave["groups"] for kind in group_kinds(group)}
                self.assertEqual("boss" in kinds, kind == "boss")
                self.assertEqual(level["clearCrystals"], {"normal": 3, "resource_horde": 4, "boss": 5}[kind])
                if kind == "resource_horde":
                    self.assertEqual(len(level["waves"]), 4)
                    self.assertEqual(kinds, {"normal", "fast"})
                if kind == "boss":
                    self.assertEqual(level["waves"][-1]["groups"][0]["type"], "boss")
                assert_loadable(self, level)

    def test_every_chapter_shape_is_loadable_across_seeds(self):
        for seed in range(20):
            data, _ = generate_chapter(with_chapter(self.base, "s", seed=seed, levelCount=100), "s", MONSTERS)
            for level in data["levels"][100:]:
                with self.subTest(seed=seed, level=level["id"]):
                    assert_loadable(self, level)

    def test_health_overrides_are_absolute_integers_in_the_game_range(self):
        for level in self.levels:
            for kind, fields in level.get("monsterOverrides", {}).items():
                self.assertIn(kind, MONSTER_TYPES)
                self.assertEqual(set(fields), {"maxHp"})
                self.assertIs(type(fields["maxHp"]), int)
                self.assertTrue(1 <= fields["maxHp"] <= MAX_HP)

    def test_boss_health_follows_the_boss_slope(self):
        data, _ = generate_chapter(with_chapter(self.base, "g1", levelCount=100), "g1", MONSTERS)
        by_stage = {level["generated"]["stage"]: level for level in data["levels"][100:]}
        default = MONSTERS["boss"]["campaignMaxHp"]
        slope = DEFAULTS["monsterHp"]["bossPerStage"]
        self.assertEqual(by_stage[110]["monsterOverrides"]["boss"]["maxHp"], round(default * (1 + slope * 10)))
        self.assertGreater(by_stage[200]["monsterOverrides"]["boss"]["maxHp"],
                           by_stage[110]["monsterOverrides"]["boss"]["maxHp"])

    def test_horde_size_grows_but_stays_within_the_cap(self):
        params = normalize_generator({"seed": 1, "levelCount": 1})
        self.assertEqual(horde_size(params, 105), 12)
        self.assertEqual(horde_size(params, 10 ** 6), params["hordeSize"]["cap"])

    def test_wave_sizes_respect_the_cap(self):
        data, _ = generate_chapter(with_chapter(self.base, "g1", levelCount=200, waveSize={"cap": 6}), "g1", MONSTERS)
        for level in data["levels"][100:]:
            if encounter_kind(level["generated"]["stage"]) != "normal":
                continue
            for wave in level["waves"]:
                self.assertLessEqual(sum(len(group_kinds(group)) for group in wave["groups"]), 6, level["id"])


class ThemeTest(unittest.TestCase):
    def blocks(self, params, count):
        return [theme_for(params, 5 * block + 1) for block in range(count)]

    def test_every_theme_appears_once_per_cycle_and_never_twice_in_a_row(self):
        params = normalize_generator({"seed": 11, "levelCount": 1})
        picks = self.blocks(params, len(THEMES) * 6)
        for cycle in range(6):
            self.assertEqual(sorted(picks[cycle * 9:cycle * 9 + 9]), sorted(THEMES))
        self.assertTrue(all(left != right for left, right in zip(picks, picks[1:])))

    def test_a_single_theme_pool_repeats_and_five_stages_share_one_theme(self):
        params = normalize_generator({"seed": 1, "levelCount": 1, "themes": ["rift"]})
        self.assertEqual(set(self.blocks(params, 5)), {"rift"})
        self.assertEqual(len({theme_for(params, stage) for stage in range(101, 106)}), 1)


class ProtectionTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.base = anchors()
        cls.first, _ = generate_chapter(with_chapter(cls.base, "g1", levelCount=50), "g1", MONSTERS)

    def regenerate(self, data, **generator):
        data = copy.deepcopy(data)
        chapter = next(item for item in data["chapters"] if item["id"] == "g1")
        chapter["generator"].update(generator)
        return generate_chapter(data, "g1", MONSTERS)

    def test_story_and_tutorial_markers_protect_generated_stages(self):
        data = copy.deepcopy(self.first)
        for n, marker in enumerate(("story", "tutorial"), start=1):
            level = next(item for item in data["levels"] if item["id"] == f"g1-{n:03d}")
            level["presence"] = marker
        result, _ = self.regenerate(data, seed=99)
        validate_campaign(result)
        self.assertEqual([item.get("presence") for item in result["levels"][100:102]], ["story", "tutorial"])

    def test_locked_levels_are_never_overwritten(self):
        data = copy.deepcopy(self.first)
        tuned = next(level for level in data["levels"] if level["id"] == "g1-010")
        tuned["locked"] = True
        tuned["name"] = "手工调过的第 110 关"
        tuned["waves"][0]["groups"][0]["count"] = 1
        before = copy.deepcopy(tuned)
        result, report = self.regenerate(data, seed=99)
        self.assertEqual(next(level for level in result["levels"] if level["id"] == "g1-010"), before)
        self.assertEqual(report["keptLocked"], ["g1-010"])
        self.assertEqual(len(report["generated"]), 49)
        self.assertNotEqual(result["levels"][100], data["levels"][100])

    def test_hand_made_levels_without_a_generation_record_are_kept(self):
        data = copy.deepcopy(self.first)
        hand = next(level for level in data["levels"] if level["id"] == "g1-003")
        del hand["generated"]
        result, report = self.regenerate(data, seed=99)
        self.assertEqual(report["keptHandMade"], ["g1-003"])
        self.assertIn(hand, result["levels"])

    def test_shrinking_removes_stale_generated_levels_but_keeps_locked_ones(self):
        data = copy.deepcopy(self.first)
        next(level for level in data["levels"] if level["id"] == "g1-040")["locked"] = True
        result, report = self.regenerate(data, levelCount=20)
        ids = [level["id"] for level in result["levels"] if level["chapter"] == "g1"]
        self.assertEqual(ids, [level_id("g1", n) for n in range(1, 21)] + ["g1-040"])
        self.assertEqual(report["keptLocked"], ["g1-040"])
        self.assertEqual(len(report["removed"]), 29)
        validate_campaign(result)

    def test_growing_appends_without_touching_the_existing_levels(self):
        result, report = self.regenerate(self.first, levelCount=60)
        self.assertEqual(result["levels"][:150], self.first["levels"])
        self.assertEqual(len(report["generated"]), 60)
        self.assertEqual(len(result["levels"]), 160)

    def test_a_chapter_cannot_claim_ids_used_elsewhere(self):
        data = copy.deepcopy(self.first)
        data["chapters"].append({"id": "g2", "name": "第二章", "generator": {"seed": 2, "levelCount": 5}})
        data["levels"].append({**copy.deepcopy(data["levels"][0]), "id": "g2-001", "chapter": "g1"})
        with self.assertRaisesRegex(ValueError, "已使用"):
            generate_chapter(data, "g2", MONSTERS)

    def test_unknown_chapter_and_missing_parameters_are_rejected(self):
        with self.assertRaises(ValueError):
            generate_chapter(self.first, "nope", MONSTERS)
        with self.assertRaises(ValueError):
            generate_chapter(self.first, "c1", MONSTERS)

    def test_chapters_stack_in_order_and_later_chapters_keep_their_place(self):
        data = with_chapter(self.base, "g1", levelCount=10)
        data["chapters"].append({"id": "g2", "name": "第二章", "generator": {"seed": 5, "levelCount": 10}})
        data, _ = generate_chapter(data, "g1", MONSTERS)
        data, report = generate_chapter(data, "g2", MONSTERS)
        self.assertEqual(report["firstStage"], 111)
        grown, _ = generate_chapter(data, "g1", MONSTERS, {"seed": 7, "levelCount": 15})
        self.assertEqual([level["chapter"] for level in grown["levels"][100:]], ["g1"] * 15 + ["g2"] * 10)
        self.assertEqual(grown["levels"][115:], data["levels"][110:])
        self.assertEqual(grown["chapters"][-2]["generator"]["levelCount"], 15)
        validate_campaign(grown)


class SchemaTest(unittest.TestCase):
    def test_generator_parameters_and_generation_records_are_validated(self):
        data = with_chapter(anchors(), "g1", levelCount=5)
        validate_campaign(data)
        broken = copy.deepcopy(data)
        broken["chapters"][-1]["generator"]["extra"] = 1
        with self.assertRaises(ValueError):
            validate_campaign(broken)
        generated, _ = generate_chapter(data, "g1", MONSTERS)
        for mutate in (lambda g: g.pop("stage"), lambda g: g.update(stage=0), lambda g: g.update(seed="7"),
                       lambda g: g.update(extra=1)):
            damaged = copy.deepcopy(generated)
            mutate(damaged["levels"][100]["generated"])
            with self.subTest(), self.assertRaises(ValueError):
                validate_campaign(damaged)

    def test_level_generation_is_a_pure_function_of_its_inputs(self):
        params = normalize_generator({"seed": 4, "levelCount": 10})
        self.assertEqual(generate_level(params, MONSTERS, "x", 3, 103), generate_level(params, MONSTERS, "x", 3, 103))
        self.assertNotEqual(generate_level(params, MONSTERS, "x", 3, 103)["waves"],
                            generate_level(params, MONSTERS, "x", 4, 103)["waves"])


if __name__ == "__main__":
    unittest.main()

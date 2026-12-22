import copy
import json
import re
import unittest
from pathlib import Path

import modifier_schema as schema
from campaign_schema import MONSTER_TYPES, validate_campaign

ROOT = Path(__file__).resolve().parents[2]
GAME = ROOT / "code/axmol/CastleGuard"
LEVEL_MODIFIERS_CPP = (GAME / "Source/Campaign/LevelModifiers.cpp").read_text(encoding="utf-8")
MODIFIER_BALANCE_CPP = (GAME / "Source/Battle/ModifierBalance.cpp").read_text(encoding="utf-8")
PRODUCTION = json.loads((GAME / "Content/config/modifiers.json").read_text(encoding="utf-8"))


def cpp_ids(name):
    """The quoted ids of a std::array initializer in LevelModifiers.cpp, without the empty None slot."""
    body = re.search(name + r"\s*=\s*\{\{?(.*?)\}\}?;", LEVEL_MODIFIERS_CPP, re.S).group(1)
    return [item for item in re.findall(r'"([^"]*)"', body) if item]


def modified(path, value, base=None):
    data = copy.deepcopy(base or PRODUCTION)
    owner = data
    *parents, leaf = path.split(".")
    for key in parents:
        owner = owner[key]
    owner[leaf] = value
    return data


class CppAgreementTest(unittest.TestCase):
    """The planner mirrors tables the game owns; reading the C++ sources keeps the two from drifting."""

    def test_ids_match_the_game(self):
        self.assertEqual(cpp_ids("AFFIX_IDS"), list(schema.AFFIXES))
        self.assertEqual(cpp_ids("RULE_IDS"), list(schema.RULES))
        self.assertEqual(cpp_ids("CHALLENGE_IDS"), list(schema.CHALLENGE_LIMITS))

    def test_challenge_limits_match_the_game(self):
        cases = {name[0].lower() + name[1:]: (int(low), int(high)) for name, low, high in
                 re.findall(r"case ChallengeKind::(\w+):\s*return \{(\d+), (\d+)\};", LEVEL_MODIFIERS_CPP)}
        self.assertEqual(cases, schema.CHALLENGE_LIMITS)

    def test_numeric_limits_match_the_game_table(self):
        rows = re.findall(r'\{"([\w.]+)",\s*([\d.]+),\s*([\d.]+)\}', MODIFIER_BALANCE_CPP)
        game = {path: (float(low), float(high)) for path, low, high in rows}
        self.assertEqual(len(game), 15)
        self.assertEqual({path: limit[:2] for path, limit in schema.LIMITS.items()}, game)

    def test_integer_fields_are_the_ones_the_game_reads_as_integers(self):
        integers = set(re.findall(r'readInt\([^"]*"[\w]+",\s*"([\w.]+)"', MODIFIER_BALANCE_CPP))
        self.assertEqual({path for path, limit in schema.LIMITS.items() if limit[2]}, integers)


class ModifiersFileTest(unittest.TestCase):
    def test_production_file_is_valid(self):
        schema.validate_modifiers(PRODUCTION, MONSTER_TYPES)

    def test_every_limit_accepts_its_edges_and_refuses_beyond_them(self):
        for path, (low, high, integer) in schema.LIMITS.items():
            for value in (low, high):
                value = int(value) if integer else value
                with self.subTest(path=path, value=value):
                    schema.validate_modifiers(modified(path, value), MONSTER_TYPES)
            step = 1 if integer else 0.01
            for value in (low - step, high + step):
                with self.subTest(path=path, value=value), self.assertRaises(ValueError):
                    schema.validate_modifiers(modified(path, value), MONSTER_TYPES)

    def test_integer_fields_refuse_fractions_and_booleans(self):
        for path, (_, _, integer) in schema.LIMITS.items():
            if integer:
                for value in (2.5, True, "3"):
                    with self.subTest(path=path, value=value), self.assertRaises(ValueError):
                        schema.validate_modifiers(modified(path, value), MONSTER_TYPES)

    def test_structure_must_match_exactly(self):
        for label, mutate in (
                ("missing affix", lambda d: d["affixes"].pop("regen")),
                ("extra affix", lambda d: d["affixes"].update(shiny=d["affixes"]["giant"])),
                ("missing rule", lambda d: d["rules"].pop("flank")),
                ("missing challenge", lambda d: d["challenges"].pop("timeLimit")),
                ("extra field", lambda d: d["rules"]["flank"].update(surprise=1)),
                ("missing field", lambda d: d["affixes"]["giant"].pop("hpScale")),
                ("extra top level", lambda d: d.update(bonus={})),
                ("blank name", lambda d: d["affixes"]["swift"].update(name="")),
                ("blank summary", lambda d: d["rules"]["headwind"].update(summary="  ")),
                ("text not a string", lambda d: d["challenges"]["spellLimit"].update(name=3)),
                ("boss reinforcement", lambda d: d["rules"]["reinforce"].update(monster="boss")),
                ("unknown reinforcement", lambda d: d["rules"]["reinforce"].update(monster="dragon")),
        ):
            data = copy.deepcopy(PRODUCTION)
            mutate(data)
            with self.subTest(label), self.assertRaises(ValueError):
                schema.validate_modifiers(data, MONSTER_TYPES)

    def test_comment_member_is_allowed(self):
        schema.validate_modifiers({**PRODUCTION, "_comment": "note"}, MONSTER_TYPES)


class EliteSpreadTest(unittest.TestCase):
    """Same cases as the C++ test "elites are spread evenly through the group"."""

    def test_spread_matches_the_game(self):
        self.assertEqual(schema.elite_indexes({"type": "normal", "count": 5, "elite": {"affix": "giant", "count": 1}}), {2})
        self.assertEqual(schema.elite_indexes({"type": "normal", "count": 6, "elite": {"affix": "swift", "count": 2}}), {2, 4})
        self.assertEqual(schema.elite_indexes({"types": ["fast", "normal", "normal"],
                                               "elite": {"affix": "giant", "count": 1}}), {1})
        self.assertEqual(schema.elite_indexes({"type": "normal", "count": 3}), set())

    def test_every_size_and_count_places_exactly_the_requested_elites(self):
        for size in range(1, 13):
            for wanted in range(1, size + 1):
                group = {"type": "normal", "count": size, "elite": {"affix": "regen", "count": wanted}}
                found = schema.elite_indexes(group)
                self.assertEqual((len(found), min(found) >= 0, max(found) < size), (wanted, True, True), (size, wanted))


class LevelFieldsTest(unittest.TestCase):
    def group(self, **extra):
        return {"type": "normal", "count": 4, **extra}

    def test_group_elite_rules(self):
        schema.validate_group_elite(self.group())
        schema.validate_group_elite(self.group(elite={"affix": "giant", "count": 4}))
        schema.validate_group_elite({"types": ["fast", "normal"], "elite": {"affix": "swift", "count": 2}})
        for bad in ({"affix": "giant"}, {"count": 1}, {"affix": "tough", "count": 1}, {"affix": "giant", "count": 0},
                    {"affix": "giant", "count": 5}, {"affix": "giant", "count": 1.0}, {"affix": "giant", "count": True},
                    {"affix": "giant", "count": 1, "extra": 1}, {"affix": ["giant"], "count": 1}, "giant"):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                schema.validate_group_elite(self.group(elite=bad))
        with self.assertRaises(ValueError):
            schema.validate_group_elite({"type": "boss", "count": 1, "elite": {"affix": "giant", "count": 1}})
        with self.assertRaises(ValueError):
            schema.validate_group_elite({"types": ["normal", "boss"], "elite": {"affix": "giant", "count": 1}})

    def level(self, **extra):
        return {"waves": [{"groups": [self.group(elite={"affix": "command", "count": 1})]}], **extra}

    def test_rule_and_challenge_rules(self):
        schema.validate_level_modifiers(self.level())
        for rule in schema.RULES:
            schema.validate_level_modifiers(self.level(rule=rule))
        for challenge in ({"kind": "spellLimit", "target": 0}, {"kind": "spellLimit", "target": 20},
                          {"kind": "timeLimit", "target": 30}, {"kind": "timeLimit", "target": 900},
                          {"kind": "commandFirst"}, {"kind": "commandFirst", "target": 0}):
            with self.subTest(challenge=challenge):
                schema.validate_level_modifiers(self.level(challenge=challenge))
        for bad in ({"kind": "spellLimit", "target": 21}, {"kind": "spellLimit", "target": -1},
                    {"kind": "timeLimit", "target": 29}, {"kind": "timeLimit", "target": 901},
                    {"kind": "timeLimit"}, {"kind": "spellLimit", "target": 1.5}, {"kind": "spellLimit", "target": True},
                    {"kind": "commandFirst", "target": 1}, {"kind": "mystery", "target": 1}, {"kind": ["spellLimit"]},
                    {"target": 5}, {"kind": "spellLimit", "target": 1, "extra": 1}, "spellLimit"):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                schema.validate_level_modifiers(self.level(challenge=bad))
        for bad_rule in ("tornado", "", None, ["flank"]):
            with self.subTest(rule=bad_rule), self.assertRaises(ValueError):
                schema.validate_level_modifiers(self.level(rule=bad_rule))

    def test_command_first_needs_a_command_elite(self):
        level = {"waves": [{"groups": [self.group(elite={"affix": "giant", "count": 1}), self.group()]}],
                 "challenge": {"kind": "commandFirst"}}
        with self.assertRaises(ValueError):
            schema.validate_level_modifiers(level)
        level["waves"][0]["groups"][1]["elite"] = {"affix": "command", "count": 1}
        schema.validate_level_modifiers(level)

    def test_campaign_validation_applies_the_same_rules(self):
        document = json.loads((GAME / "Content/config/waves.json").read_text(encoding="utf-8"))
        document["levels"] = document["levels"][:3]
        validate_campaign(document)
        level = copy.deepcopy(document["levels"][0])
        group = level["waves"][0]["groups"][0]
        group.update({"type": "normal", "count": 4, "elite": {"affix": "command", "count": 1}})
        level.update(rule="flank", challenge={"kind": "commandFirst"})
        document["levels"][0] = level
        validate_campaign(document)
        group["elite"]["count"] = 9
        with self.assertRaises(ValueError):
            validate_campaign(document)


if __name__ == "__main__":
    unittest.main()

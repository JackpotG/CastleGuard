import copy
import json
import re
import unittest
from pathlib import Path

import codex_schema as schema
from campaign_schema import MONSTER_TYPES

ROOT = Path(__file__).resolve().parents[2]
GAME = ROOT / "code/axmol/CastleGuard"
CODEX_HEADER = (GAME / "Source/Battle/MonsterCodex.h").read_text(encoding="utf-8")
CODEX_CPP = (GAME / "Source/Battle/MonsterCodex.cpp").read_text(encoding="utf-8")
PRODUCTION = json.loads((GAME / "Content/config/monsters.json").read_text(encoding="utf-8"))["monsters"]


def cpp_constant(name):
    return int(re.search(name + r"\s*=\s*(\d+);", CODEX_HEADER).group(1))


def edited(monster, path, value):
    monsters = copy.deepcopy(PRODUCTION)
    owner = monsters[monster]["codex"]
    *parents, leaf = path.split(".")
    for key in parents:
        owner = owner[key]
    owner[leaf] = value
    return monsters


class CodexSchemaTest(unittest.TestCase):
    def test_limits_match_the_game_header(self):
        self.assertEqual(schema.NAME_LIMIT, cpp_constant("NAME_LIMIT"))
        self.assertEqual(schema.LINE_LIMIT, cpp_constant("LINE_LIMIT"))
        self.assertEqual(schema.REWARD_LIMIT, cpp_constant("REWARD_LIMIT"))
        self.assertEqual(schema.describe()["nameLimit"], schema.NAME_LIMIT)

    def test_production_codex_is_complete_legal_and_equals_the_built_in_defaults(self):
        schema.validate_codex(PRODUCTION)
        self.assertEqual(set(PRODUCTION), MONSTER_TYPES)
        defaults = {}
        for type_name, name, tactic, note in re.findall(
                r'set\(MonsterType::(\w+),\s*"([^"]*)",\s*"([^"]*)",\s*"([^"]*)"\)', CODEX_CPP):
            defaults[type_name.lower()] = (name, tactic, note)
        self.assertEqual(set(defaults), MONSTER_TYPES)
        for monster_id, monster in PRODUCTION.items():
            codex = monster["codex"]
            self.assertEqual((codex["name"], codex["tactic"], codex["note"]), defaults[monster_id], monster_id)
            self.assertEqual(codex["reward"], {"coins": 0, "crystals": 0}, monster_id)

    def test_old_tables_without_codex_stay_valid(self):
        monsters = copy.deepcopy(PRODUCTION)
        for monster in monsters.values():
            del monster["codex"]
        schema.validate_codex(monsters)

    def test_text_edges(self):
        for path, limit in (("name", schema.NAME_LIMIT), ("tactic", schema.LINE_LIMIT), ("note", schema.LINE_LIMIT)):
            schema.validate_codex(edited("normal", path, "字" * limit))
            schema.validate_codex(edited("normal", path, "x" * limit))
            for bad in ("", "字" * (limit + 1), " 字", "字 ", "第一行\n第二行", "tab\t", 7, None, ["字"]):
                with self.assertRaises(ValueError, msg=f"{path}={bad!r}"):
                    schema.validate_codex(edited("normal", path, bad))

    def test_reward_edges(self):
        for field in schema.REWARD_FIELDS:
            for good in (0, 1, schema.REWARD_LIMIT):
                schema.validate_codex(edited("ghost", f"reward.{field}", good))
            for bad in (-1, schema.REWARD_LIMIT + 1, 1.5, True, "3", None):
                with self.assertRaises(ValueError, msg=f"{field}={bad!r}"):
                    schema.validate_codex(edited("ghost", f"reward.{field}", bad))

    def test_unknown_or_missing_fields_are_refused(self):
        for mutate in (lambda c: c.pop("name"), lambda c: c.pop("tactic"), lambda c: c.pop("note"),
                       lambda c: c.update(title="x"), lambda c: c["reward"].pop("coins"),
                       lambda c: c["reward"].update(gems=1), lambda c: c.update(reward=3)):
            monsters = copy.deepcopy(PRODUCTION)
            mutate(monsters["normal"]["codex"])
            with self.assertRaises(ValueError):
                schema.validate_codex(monsters)
        monsters = copy.deepcopy(PRODUCTION)
        monsters["normal"]["codex"] = "text"
        with self.assertRaises(ValueError):
            schema.validate_codex(monsters)

    def test_reward_may_be_left_out(self):
        monsters = copy.deepcopy(PRODUCTION)
        del monsters["fast"]["codex"]["reward"]
        schema.validate_codex(monsters)


if __name__ == "__main__":
    unittest.main()

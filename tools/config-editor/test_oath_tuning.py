import json
from pathlib import Path
import tempfile
import unittest

from check_workbench import check_tables
from server import CONFIG_PATHS
from oath_tuning import TUNING, validate_tuning
from oath_schema import validate_oath

CONFIG = Path(__file__).resolve().parents[2] / "code/axmol/CastleGuard/Content/config/oath.json"


class TuningTest(unittest.TestCase):
    def test_project_check_detects_unregistered_tables_and_missing_fields(self):
        with tempfile.TemporaryDirectory() as folder:
            directory = Path(folder)
            for path in CONFIG_PATHS.values():
                (directory / path.name).write_bytes((CONFIG.parent / path.name).read_bytes())
            check_tables(directory)
            nested = directory / "growth" / "new-tree.json"
            nested.parent.mkdir()
            nested.write_text("{}", encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "growth/new-tree.json"):
                check_tables(directory)
            nested.unlink()
            table = directory / CONFIG.name
            data = json.loads(table.read_text(encoding="utf-8"))
            del data["tuning"]["reloadGain"]
            table.write_text(json.dumps(data), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "reloadGain"):
                check_tables(directory)
            (directory / "unregistered.json").write_text("{}", encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "unregistered.json"):
                check_tables(directory)

    def test_current_and_legacy_contracts(self):
        data = json.loads(CONFIG.read_text(encoding="utf-8"))
        validate_oath(data, complete=True)
        del data["tuning"]
        validate_oath(data)
        with self.assertRaises(ValueError):
            validate_oath(data, complete=True)
        with self.assertRaises(ValueError):
            validate_oath({**data, "newUnknownField": 42})

    def test_every_field_refuses_out_of_range_and_non_numeric_values(self):
        for key, spec in TUNING["fields"].items():
            bad = [None, True, "3", spec["low"] - 1, spec["high"] + 1]
            if spec["kind"] != "FLOAT":
                bad.append(spec["low"] + 0.5)
            for value in bad:
                with self.subTest(field=key, value=value), self.assertRaises(ValueError):
                    if spec["kind"] == "ROW":
                        value = [value, *spec["default"][1:]]
                    validate_tuning({key: value})

    def test_shared_constraints_and_damaged_rows(self):
        for left, right, message in TUNING["pairs"]:
            a, b = TUNING["fields"][left], TUNING["fields"][right]
            low, high = b["low"], a["high"]
            if a["kind"] == "ROW":
                low, high = [low] * len(b["default"]), [high] * len(a["default"])
            with self.subTest(pair=message), self.assertRaisesRegex(ValueError, message):
                validate_tuning({left: high, right: low})
        for bad in ({"typo": 1}, {"floorLevels": [1]}, {"levelCaps": [6, 5, 10, 30, 45, 60]}, None):
            with self.assertRaises(ValueError):
                validate_tuning(bad)

    def test_tower_cards_and_graph_validation(self):
        from copy import deepcopy
        from oath_tree_schema import LAYOUT, validate_tree
        nodes = LAYOUT["defaults"]
        validate_tree(nodes)
        for patch in ({"id": "missing"}, {"treeRow": -1}, {"treeRow": LAYOUT["machineRows"]},
                      {"treeX": .96}, {"treeX": nodes[1]["treeX"]},
                      {"icon": "invented"}, {"name": "blank\nline"}, {"any": 1},
                      {"prerequisites": [{"id": "part.ring", "level": 1}]},
                      {"unlockStage": True}, {"initialLevel": 7}, {"track": "machine"}):
            changed = deepcopy(nodes)
            changed[0].update(patch)
            with self.subTest(patch=patch), self.assertRaises(ValueError):
                validate_tree(changed)
        extra = dict(id="bonus", track="machine", treeRow=3, treeX=.5, name="加速", icon="strength",
                     prerequisites=[dict(id="part.ring", level=1)], any=False, costs=[10], currency="coins",
                     costIncrement=3, levelMode="infinite", effects=[dict(attribute="turnBase", values=[.25], increment=.1)])
        validate_tree(nodes + [extra])
        validate_tree(nodes + [{**extra, "treeRow": 6}])
        with self.assertRaises(ValueError):
            validate_tree(nodes + [{**extra, "track": "return", "treeRow": 4,
                                    "prerequisites": [dict(id="miracle.return.0", level=1)]}])
        effect = dict(attribute="turnBase", operation="multiply", values=[1.25], growth="exponential", increment=1.1)
        validate_tree(nodes + [{**extra, "effects": [effect]}])
        for patch in ({"values": [0]}, {"increment": 0}, {"operation": "unknown"}, {"growth": "unknown"}):
            with self.assertRaises(ValueError):
                validate_tree(nodes + [{**extra, "effects": [{**effect, **patch}]}])
        for patch in ({"effects": []}, {"costs": [1, 2]}, {"id": "machine"}, {"currency": "other"},
                      {"prerequisites": [dict(id="miracle.return.2", level=1)]},
                      {"effects": [dict(attribute="firstFaith", values=[.25], increment=1)]}):
            with self.subTest(patch=patch), self.assertRaises(ValueError):
                validate_tree(nodes + [{**extra, **patch}])

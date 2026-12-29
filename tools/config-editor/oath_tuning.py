"""Project the game's numeric declarations into the planner form and save validator."""
import csv
import json
import re
from pathlib import Path

SOURCE = Path(__file__).resolve().parents[2] / "code/axmol/CastleGuard/Source/Oath"


def declarations(filename):
    for line in (SOURCE / filename).read_text(encoding="utf-8").splitlines():
        if not line.strip() or line.startswith("//"):
            continue
        match = re.fullmatch(r"OATH_(INT|FLOAT|ROW|LE)\((.*)\)", line)
        if not match:
            raise ValueError(f"自动机字段定义无法识别 {filename} {line}")
        yield match[1], next(csv.reader([match[2]], skipinitialspace=True, strict=True))


def schema():
    fields = {}
    for filename in ("MachineTuning.def", "OathTuning.def"):
        for kind, row in declarations(filename):
            if kind == "ROW":
                key, count, low, high, section, label, *items = row
                default = list(map(int, items))
                if int(count) != len(default):
                    raise ValueError(f"{key} 数组长度不符")
            else:
                key, low, high, value, section, label = row
                default = json.loads(value)
            if key in fields or not re.fullmatch(r"[a-z][a-zA-Z0-9]*", key):
                raise ValueError(f"自动机字段名无效或重复 {key}")
            fields[key] = dict(kind=kind, low=json.loads(low), high=json.loads(high),
                               default=default, section=section, label=label)
    pairs = [row[1:] for _, row in declarations("TuningLimits.def")]
    return dict(fields=fields, pairs=pairs, ascending=["floorLevels", "levelCaps"])


TUNING = schema()


def validate_tuning(values, complete=False):
    fields = TUNING["fields"]
    if not isinstance(values, dict):
        raise ValueError("自动机参数应为对象")
    unknown = values.keys() - fields.keys()
    missing = fields.keys() - values.keys()
    if unknown or (complete and missing):
        raise ValueError("自动机配表和游戏字段不一致 " + ", ".join(sorted(unknown or missing)))
    rows = {}
    for key, field in fields.items():
        value = values.get(key, field["default"])
        if field["kind"] == "ROW":
            if not isinstance(value, list) or len(value) != len(field["default"]):
                raise ValueError(field["label"] + "数量不符")
            rows[key] = value
        else:
            rows[key] = [value]
        types = (int, float) if field["kind"] == "FLOAT" else (int,)
        for item in rows[key]:
            if type(item) not in types or not field["low"] <= item <= field["high"]:
                unit = "数值" if field["kind"] == "FLOAT" else "整数"
                raise ValueError(f'{field["label"]} 须为 {field["low"]} 至 {field["high"]} 的{unit}')
        if key in TUNING["ascending"] and sorted(value) != value:
            raise ValueError(field["label"] + "不能随进阶降低")
    for before, after, message in TUNING["pairs"]:
        if any(a > b for a, b in zip(rows[before], rows[after])):
            raise ValueError(message)

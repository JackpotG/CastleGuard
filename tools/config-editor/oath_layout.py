"""Use the game's tower slots, geometry and mechanical connections in the planner."""
from pathlib import Path
import re

from growth_lore import PARTS, BRANCHES

SOURCE = Path(__file__).resolve().parents[2] / "code/axmol/CastleGuard/Source"


def records(path):
    for text in (SOURCE / path).read_text(encoding="utf-8").splitlines():
        if not text.strip() or text.startswith("//"):
            continue
        match = re.fullmatch(r"OATH_(SLOTS|DISTANCE|LINK|EFFECT|ICON|BRANCH)\((.*)\)", text)
        if not match:
            raise ValueError(f"未知钟楼布局定义 {text}")
        yield match[1], [arg.strip() for arg in match[2].split(",")]


def describe_layout():
    layout = {"supplies": {}, "slots": []}
    for kind, args in records("UI/OathLayout.def"):
        if kind == "SLOTS":
            layout["slots"].append(["machine" if key == "PartCount" else key.lower() for key in args])
        else:
            name, value = args
            layout[name] = int(value)
    if sorted(key for row in layout["slots"] for key in row) != sorted(["machine", *PARTS]):
        raise ValueError("游戏机件布局与工作台机件不一致")
    for _, (source, target) in records("Oath/MachineLinks.def"):
        source, target = source.lower(), target.lower()
        if source not in PARTS or target not in PARTS or target in layout["supplies"] or target == source:
            raise ValueError(f"游戏机件联动无效 {source} → {target}")
        layout["supplies"][target] = source
    frames = {"part."+part: "oath/part-"+str(i) for i, part in enumerate(PARTS)}
    for kind, (key, *values) in records("UI/OathIcons.def"):
        if kind == "ICON":
            frames[key] = values[0].strip('"')
        else:
            for i, frame in enumerate(values):
                frames[f"miracle.{key}.{i}"] = frame.strip('"')
    layout["frames"] = frames
    layout["defaults"] = default_nodes(layout)
    if set(frames) != {n["id"] for n in layout["defaults"]} | {"extra"}:
        raise ValueError("钟楼节点与图标登记不一致")
    layout["bonuses"] = [key for _, (_, key) in records("Oath/TowerEffects.def")]
    return layout


def default_nodes(layout):
    width = layout["width"]
    def node(key, x, row, parents=(), any_parent=False):
        return dict(id=key, treeX=round(.5+x/width, 8), treeRow=row, any=any_parent,
                    prerequisites=[dict(id=p, level=1) for p in parents])
    result = []
    for row, slots in enumerate(layout["slots"]):
        step = layout["columnStep"] * (2 if len(slots) == 2 else 1)
        for i, key in enumerate(slots):
            result.append(node("machine" if key == "machine" else "part."+key, (i-(len(slots)-1)/2)*step, row))
    for i, branch in enumerate(BRANCHES):
        prefix = "miracle."+branch+"."
        root = prefix+"0"
        result.extend([node(root, (i-1.5)*layout["columnStep"], 0),
                       node(prefix+"1", -layout["columnStep"], 1, [root]),
                       node(prefix+"2", layout["columnStep"], 1, [root]),
                       node(prefix+"3", 0, 2, [prefix+"1", prefix+"2"], True)])
    return result

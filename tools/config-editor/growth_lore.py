"""Optional one-line captions shared by the progression tree and the clock tower."""

PARTS = "ring motor brake winch lens tracker range computer stabilizer command core".split()
BRANCHES = "descent shelter judgment return".split()
BUFFS = frozenset(("multi_shot", "rapid_fire", "critical", "elemental_arrow"))
TOWER_CAPTIONS = frozenset(
    ["prayer"] + [f"tier.{n}" for n in range(1, 7)] +
    [f"part.{key}" for key in PARTS] +
    [f"miracle.{branch}.{n}" for branch in BRANCHES for n in range(4)]
)


def validate_caption(line):
    if not isinstance(line, str) or any(c in line for c in ("\r", "\n", "\0")):
        raise ValueError("题记应为单行文字，留空即可隐藏")


def validate_captions(table, keys):
    if not isinstance(table, dict) or not set(table).issubset(keys):
        raise ValueError("请检查题记的节点编号")
    for text in table.values():
        validate_caption(text)

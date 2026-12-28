"""Deterministic offline generator for campaign levels (CG-M2-CONTENT-02).

The generator bakes levels into the same ``waves.json`` structure the hand-made
levels use, so the game, previewer and validators need no special cases.

Three rules keep it reviewable:

* Determinism. A level is a pure function of (chapter seed, slot number, global
  stage number, the parameters and ``monsters.json``). Randomness comes from the
  SplitMix64 stream below, never from ``random``: the standard library is free to
  change how ``choice`` or ``shuffle`` consume numbers between releases, and that
  would silently rewrite every generated level.
* Independence. Each level draws from its own stream, so changing ``levelCount``
  or locking a level never changes its neighbours.
* Protection. Levels marked ``locked`` (and hand-made levels without a
  ``generated`` marker) are never overwritten or deleted.

Generation runs in three layers: level (kind, role, theme, wave sizes), wave
(who appears) and group (spawn order, intervals, delays, formations).
"""

import copy
import math

from campaign_schedule import encounter_kind

RECIPE = "standard-1"
LANES = 12  # FORMATION_LANE_COUNT in CampaignConfig.h: a row formation must fit.
MAX_HP = 99999
MASK = (1 << 64) - 1

KEY_THEME, KEY_LEVEL = 1, 2

DEFAULTS = {
    "waveSize": {"start": 7.0, "perStage": 0.008, "cap": 10},
    "hordeSize": {"start": 12.0, "perStage": 0.01, "cap": 16},
    "spawnInterval": {"base": 1.2, "floor": 0.85, "perStage": 0.0008},
    "monsterHp": {"anchorStage": 100, "perStage": 0.006, "bossPerStage": 0.005, "relax": 0.85, "challenge": 1.15},
}
LIMITS = {
    "waveSize": {"start": (3, 12), "perStage": (0, 0.1), "cap": (3, LANES)},
    "hordeSize": {"start": (6, 20), "perStage": (0, 0.1), "cap": (6, 20)},
    "spawnInterval": {"base": (0.3, 5), "floor": (0.3, 5), "perStage": (0, 0.01)},
    "monsterHp": {"anchorStage": (1, 1000), "perStage": (0, 0.1), "bossPerStage": (0, 0.1),
                  "relax": (0.1, 1), "challenge": (1, 5)},
}
INTEGER_FIELDS = {("waveSize", "cap"), ("hordeSize", "cap"), ("monsterHp", "anchorStage")}

# Special monsters: most that appear in one wave, and the gap between their spawns.
TRAITS = {
    "fast": (4, 1.2), "ranged": (3, 1.6), "shield": (1, 2.0), "buckler": (2, 1.8), "bomber": (4, 1.3), "flyer": (4, 1.4),
    "healer": (2, 2.5), "splitter": (3, 2.2), "rager": (3, 1.6), "ghost": (4, 1.3),
    "summoner": (1, 2.5), "aegis": (2, 2.3),
}
THEMES = {
    "vanguard": ("先锋", "normal", ("fast", "ranged", "buckler")),
    "rift": ("裂隙", "normal", ("splitter", "summoner")),
    "dusk": ("暮影", "normal", ("ghost", "healer")),
    "blast": ("爆破", "normal", ("bomber", "rager", "shield")),
    "sky": ("天幕", "fast", ("flyer", "ranged", "aegis")),
    "iron": ("铁壁", "normal", ("rager", "aegis", "shield", "buckler")),
    "phantom": ("幽冥", "normal", ("ghost", "summoner", "aegis")),
    "wing": ("羽援", "fast", ("flyer", "healer", "ranged")),
    "fury": ("狂袭", "normal", ("rager", "aegis")),
}
# role: (waves, wave size factor, share of specials, how many special kinds are in play, name suffix)
ROLES = (
    (2, 0.85, 0.35, 1, "试锋"),
    (3, 0.75, 0.45, 2, "交锋"),
    (3, 0.85, 0.50, 3, "围攻"),
    (2, 1.00, 0.30, 1, "回潮"),
)
CRYSTALS = {"normal": 3, "resource_horde": 4, "boss": 5}


class Rng:
    """SplitMix64. Keys fold into the starting state, so streams are independent."""

    def __init__(self, *keys):
        state = 0
        for key in keys:
            state = _mix((state + key) & MASK)
        self.state = state

    def next_u64(self):
        self.state = (self.state + 0x9E3779B97F4A7C15) & MASK
        return _mix(self.state)

    def random(self):
        return (self.next_u64() >> 11) * (1.0 / (1 << 53))

    def integer(self, low, high):
        return low + int(self.random() * (high - low + 1))

    def chance(self, probability):
        return self.random() < probability

    def choice(self, items):
        return items[self.integer(0, len(items) - 1)]

    def shuffled(self, items):
        items = list(items)
        for index in range(len(items) - 1, 0, -1):
            other = self.integer(0, index)
            items[index], items[other] = items[other], items[index]
        return items


def _mix(value):
    value = ((value ^ (value >> 30)) * 0xBF58476D1CE4E5B9) & MASK
    value = ((value ^ (value >> 27)) * 0x94D049BB133111EB) & MASK
    return value ^ (value >> 31)


def half_up(value):
    return int(math.floor(value + 0.5))


def clean(value):
    return round(value, 2)


def _number(value):
    return type(value) in (int, float) and math.isfinite(value)


def normalize_generator(raw):
    """Validate chapter generator parameters and return them with defaults filled in."""
    if not isinstance(raw, dict):
        raise ValueError("章节生成器参数必须为对象")
    allowed = {"seed", "levelCount", "themes", *DEFAULTS}
    if set(raw) - allowed:
        raise ValueError("章节生成器含有不支持的参数：" + "、".join(sorted(set(raw) - allowed)))
    seed, count = raw.get("seed"), raw.get("levelCount")
    if type(seed) is not int or not 0 <= seed <= 2147483647:
        raise ValueError("生成器种子必须为 0 至 2147483647 的整数")
    if type(count) is not int or not 1 <= count <= 200:
        raise ValueError("生成关数必须为 1 至 200 的整数")
    themes = raw.get("themes", list(THEMES))
    if (not isinstance(themes, list) or not themes or len(set(themes)) != len(themes)
            or any(theme not in THEMES for theme in themes)):
        raise ValueError("主题列表无效、为空或重复")
    result = {"seed": seed, "levelCount": count, "themes": list(themes)}
    for group, defaults in DEFAULTS.items():
        given = raw.get(group, {})
        if not isinstance(given, dict) or set(given) - set(defaults):
            raise ValueError(f"生成器参数 {group} 含有不支持的字段")
        result[group] = {}
        for key, default in defaults.items():
            value = given.get(key, default)
            low, high = LIMITS[group][key]
            integer = (group, key) in INTEGER_FIELDS
            if not _number(value) or not low <= value <= high or (integer and type(value) is not int):
                raise ValueError(f"生成器参数 {group}.{key} 须在 {low} 至 {high} 之间" + ("的整数" if integer else ""))
            result[group][key] = value
    if result["spawnInterval"]["floor"] > result["spawnInterval"]["base"]:
        raise ValueError("出怪间隔下限不能大于初始间隔")
    return result


def describe():
    """Defaults, limits and themes, for the planner's form; the page keeps no copy of them."""
    return {
        "recipe": RECIPE,
        "seed": {"min": 0, "max": 2147483647},
        "levelCount": {"min": 1, "max": 200},
        "defaults": copy.deepcopy(DEFAULTS),
        "limits": {group: {key: {"min": low, "max": high, "integer": (group, key) in INTEGER_FIELDS}
                           for key, (low, high) in fields.items()} for group, fields in LIMITS.items()},
        "themes": [{"id": identity, "name": name, "filler": filler, "specials": list(specials)}
                   for identity, (name, filler, specials) in THEMES.items()],
    }


def level_id(chapter_id, ordinal):
    return f"{chapter_id}-{ordinal:03d}"


def theme_for(params, stage):
    """The theme of the five-stage block holding ``stage``.

    Themes cycle through a shuffled pool, so each appears equally often. The only
    look-back is one cycle, to keep the same theme from opening two blocks in a row.
    """
    pool, block = params["themes"], (stage - 1) // 5
    cycle, slot = divmod(block, len(pool))

    def order(index):
        return Rng(params["seed"], KEY_THEME, index).shuffled(pool)

    current = order(cycle)
    if cycle > 0 and len(pool) >= 3 and order(cycle - 1)[-1] == current[0]:
        current[0], current[1] = current[1], current[0]
    return current[slot]


def wave_size(params, stage):
    size = params["waveSize"]
    return min(size["cap"], size["start"] + size["perStage"] * (stage - 101))


def horde_size(params, stage):
    size = params["hordeSize"]
    return min(size["cap"], half_up(size["start"] + size["perStage"] * (stage - 101)))


def spawn_interval(params, stage):
    timing = params["spawnInterval"]
    return clean(max(timing["floor"], timing["base"] - timing["perStage"] * (stage - 101)))


def hp_factor(params, stage, kind, role):
    """How far a monster's health sits above the campaign default at this stage and role."""
    hp = params["monsterHp"]
    slope = hp["bossPerStage"] if kind == "boss" else hp["perStage"]
    factor = max(0.25, 1 + slope * (stage - hp["anchorStage"]))
    if kind == "normal" and role == 2:
        factor *= hp["challenge"]
    elif kind == "resource_horde" or (kind == "normal" and role in (0, 3)):
        factor *= hp["relax"]
    return factor


def specials_for_wave(theme_specials, kinds_in_play, wave_index, total):
    """Split ``total`` special slots among the kinds in play, rotating the favourite per wave."""
    kinds = list(theme_specials[:kinds_in_play])
    kinds = kinds[wave_index % len(kinds):] + kinds[:wave_index % len(kinds)]
    counts = {kind: 0 for kind in kinds}
    placed = 0
    while placed < total:
        progressed = False
        for kind in kinds:
            if placed < total and counts[kind] < TRAITS[kind][0]:
                counts[kind] += 1
                placed += 1
                progressed = True
        if not progressed:
            break
    return [(kind, count) for kind, count in counts.items() if count]


def filler_group(rng, filler, count, interval, role):
    group = {"interval": interval, "type": filler, "count": count, "delay": 0}
    if count <= LANES and rng.chance(0.7 if role == 3 else 0.25):
        group["formation"] = "row"
    elif count > 1 and rng.chance(0.2):
        group["formation"] = "column"
    return group


def special_groups(rng, specials, start, interval):
    """Special groups after the filler, one after another, from any of the three gates."""
    groups, cursor = [], start
    for kind, count in specials:
        gap = max(interval, TRAITS[kind][1])
        group = {"interval": clean(gap), "delay": clean(cursor), "type": kind, "count": count}
        side = rng.choice(("spawn", "left", "right"))
        if side != "spawn":
            group["from"] = side
        groups.append(group)
        cursor += (count - 1) * gap + rng.integer(15, 30) / 10
    return groups


def normal_waves(params, rng, stage, role, theme):
    count, factor, share, kinds_in_play, _ = ROLES[role]
    _, filler, theme_specials = THEMES[theme]
    interval = spawn_interval(params, stage)
    base = wave_size(params, stage) * factor
    waves = []
    for index in range(count):
        size = max(3, half_up(base) - (1 if count == 3 and index == 2 else 0))
        slots = min(size - 1, max(1, half_up(size * share)))
        specials = specials_for_wave(theme_specials, kinds_in_play, index, slots)
        filler_count = size - sum(n for _, n in specials)
        groups = [filler_group(rng, filler, filler_count, interval, role)]
        start = max(2.0, (filler_count - 1) * interval * 0.6) if "formation" not in groups[0] else 2.5
        groups += special_groups(rng, specials, start, interval)
        waves.append({"name": ("前锋", "冲阵", "追击")[index], "restAfter": 2.5, "groups": groups})
    return waves


def boss_waves(params, rng, stage, theme):
    _, filler, theme_specials = THEMES[theme]
    interval = spawn_interval(params, stage)
    escort = 2 + max(0, stage - 100) // 100
    support = theme_specials[min(1, len(theme_specials) - 1)]
    warm = [
        {"name": "前锋", "restAfter": 2.5,
         "groups": [{"interval": interval, "type": filler, "count": 3, "delay": 0},
                    *special_groups(rng, [(theme_specials[0], 1)], 2.9, interval)]},
        {"name": "冲阵", "restAfter": 2.5,
         "groups": [{"interval": interval, "formation": "column", "type": filler, "count": 2, "delay": 0},
                    *special_groups(rng, [(theme_specials[-1], 1)], 2.0, interval),
                    {"interval": interval, "delay": 5, "type": filler, "count": 1,
                     "from": rng.choice(("left", "right"))}]},
    ]
    finale = {"name": "首领", "restAfter": 3, "groups": [
        {"type": "boss", "count": 1, "interval": 3.6, "delay": 0.0},
        {"interval": interval, "delay": clean(rng.integer(45, 65) / 10), "type": filler, "count": escort},
        *special_groups(rng, [(support, min(2, TRAITS[support][0]))], rng.integer(90, 110) / 10, interval)]}
    return warm + [finale]


def horde_waves(params, rng, stage):
    size = horde_size(params, stage)
    rows = size // 2
    fast = size - rows
    shapes = (("前锋横阵", "row", "column"), ("长列冲锋", "column", None),
              ("第二道横阵", "row", None), ("怪潮终袭", "row", "column"))
    waves = []
    for name, front, back in shapes:
        pace = clean(1.5 + rng.integer(0, 2) / 10)
        waves.append({"name": name, "restAfter": 2.5, "groups": [
            {"type": "normal", "count": rows, "formation": front, "interval": pace},
            {"type": "fast", "count": fast, **({"formation": back} if back else {}),
             "interval": clean(pace + 0.1), "delay": 7 + 4 * (front == "column")}]})
    return waves


def group_kinds(group):
    return list(group["types"]) if "types" in group else [group["type"]] * group["count"]


def hp_overrides(params, monsters, stage, kind, role, waves):
    """Absolute ``maxHp`` for each type in the level; types left at the default are omitted."""
    result = {}
    for wave in waves:
        for group in wave["groups"]:
            for monster in set(group_kinds(group)):
                # Escorts in a boss level follow the ordinary slope, not the boss one.
                scope = "boss" if monster == "boss" else "normal" if kind == "boss" else kind
                default = monsters[monster].get("campaignMaxHp", monsters[monster]["maxHp"])
                hp = min(MAX_HP, max(1, half_up(default * hp_factor(params, stage, scope, role))))
                if hp != half_up(default):
                    result[monster] = {"maxHp": hp}
    return dict(sorted(result.items()))


def generate_level(params, monsters, chapter_id, ordinal, stage):
    """Build one level for chapter slot ``ordinal`` (1-based) at global ``stage``."""
    kind = encounter_kind(stage)
    role = (stage - 1) % 5
    theme = theme_for(params, stage)
    rng = Rng(params["seed"], KEY_LEVEL, ordinal)
    if kind == "boss":
        waves, suffix = boss_waves(params, rng, stage, theme), "首领"
    elif kind == "resource_horde":
        waves, suffix = horde_waves(params, rng, stage), "怪潮"
    else:
        waves, suffix = normal_waves(params, rng, stage, role, theme), ROLES[role][4]
    level = {
        "id": level_id(chapter_id, ordinal), "chapter": chapter_id, "locked": False,
        "generated": {"seed": params["seed"], "recipe": RECIPE, "stage": stage},
        "name": f"第 {stage} 关 · {THEMES[theme][0]}{suffix}", "clearCrystals": CRYSTALS[kind],
    }
    overrides = hp_overrides(params, monsters, stage, kind, role, waves)
    if overrides:
        level["monsterOverrides"] = overrides
    level["waves"] = waves
    return level


def insert_position(data, chapter_id):
    """Where a chapter's run of levels starts; mirrors ChapterEditor.moveLevel in the tool."""
    levels = data["levels"]
    own = [index for index, level in enumerate(levels) if level["chapter"] == chapter_id]
    if own:
        return own[0]
    order = [chapter["id"] for chapter in data["chapters"]]
    rank = order.index(chapter_id)
    for index, level in enumerate(levels):
        if order.index(level["chapter"]) > rank:
            return index
    return len(levels)


def replaceable(level):
    return not level.get("locked", False) and "presence" not in level and "generated" in level


def generate_chapter(data, chapter_id, monsters, generator=None):
    """Return ``(new_data, report)`` with the chapter regenerated; ``data`` is not modified."""
    chapter = next((item for item in data["chapters"] if item["id"] == chapter_id), None)
    if chapter is None:
        raise ValueError("章节不存在")
    params = normalize_generator(generator if generator is not None else chapter.get("generator"))
    result = copy.deepcopy(data)
    for item in result["chapters"]:
        if item["id"] == chapter_id:
            item["generator"] = copy.deepcopy(generator if generator is not None else chapter["generator"])
    current = [level for level in result["levels"] if level["chapter"] == chapter_id]
    others = [level for level in result["levels"] if level["chapter"] != chapter_id]
    existing = {level["id"]: level for level in current}
    slots = {level_id(chapter_id, n) for n in range(1, params["levelCount"] + 1)}
    clash = slots & {level["id"] for level in others}
    if clash:
        raise ValueError("其他章节已使用生成关卡 ID：" + "、".join(sorted(clash)[:3]))
    # Levels before the chapter's first level are all in other chapters, so the index is the stage offset.
    start = offset = insert_position(result, chapter_id)
    report = {"chapter": chapter_id, "firstStage": offset + 1, "generated": [], "keptLocked": [],
              "keptHandMade": [], "removed": []}
    block = []
    for ordinal in range(1, params["levelCount"] + 1):
        identity = level_id(chapter_id, ordinal)
        kept = existing.get(identity)
        if kept is not None and not replaceable(kept):
            block.append(kept)
            report["keptLocked" if kept.get("locked", False) else "keptHandMade"].append(identity)
        else:
            block.append(generate_level(params, monsters, chapter_id, ordinal, offset + ordinal))
            report["generated"].append(identity)
    for level in current:
        if level["id"] in slots:
            continue
        if replaceable(level):
            report["removed"].append(level["id"])
        else:
            block.append(level)
            report["keptLocked" if level.get("locked", False) else "keptHandMade"].append(level["id"])
    result["levels"] = others[:start] + block + others[start:]
    return result, report

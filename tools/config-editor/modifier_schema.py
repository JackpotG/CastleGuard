"""Validation for elite affixes, battlefield rules and challenge goals.

The game loads the same data in Source/Campaign/LevelModifiers.* (what a level may reference) and
Source/Battle/ModifierBalance.* (modifiers.json strength and text). This file mirrors their ids and
limits so the planner refuses what the game would refuse; test_modifier_schema.py reads those C++
sources and fails if either side drifts.
"""

import math

AFFIXES = ("giant", "swift", "regen", "command")
RULES = ("flank", "manaSurge", "headwind", "reinforce")
# Allowed challenge targets (minimum, maximum). commandFirst takes no target.
# There is deliberately no time-limit challenge: the main game has no time pressure.
CHALLENGE_LIMITS = {"spellLimit": (0, 20), "commandFirst": (0, 0)}

AFFIX_FIELDS = {
    "giant": ("hpScale", "bodyScale", "speedScale"),
    "swift": ("speedScale", "intervalScale"),
    "regen": ("idleSeconds", "healPerSecond"),
    "command": ("radius", "speedScale", "powerScale"),
}
RULE_FIELDS = {
    "flank": ("every",),
    "manaSurge": ("regenScale",),
    "headwind": ("arrowSpeedScale",),
    "reinforce": ("perWave", "monster"),
}
# Numeric fields of modifiers.json by their path: (minimum, maximum, integer).
LIMITS = {
    "affixes.giant.hpScale": (1.0, 10.0, False),
    "affixes.giant.bodyScale": (1.0, 2.0, False),
    "affixes.giant.speedScale": (0.3, 1.0, False),
    "affixes.swift.speedScale": (1.0, 3.0, False),
    "affixes.swift.intervalScale": (0.2, 1.0, False),
    "affixes.regen.idleSeconds": (0.5, 30.0, False),
    "affixes.regen.healPerSecond": (0.01, 1.0, False),
    "affixes.command.radius": (40.0, 400.0, False),
    "affixes.command.speedScale": (1.0, 2.0, False),
    "affixes.command.powerScale": (1.0, 3.0, False),
    "eliteCoinBonus": (0, 20, True),
    "rules.flank.every": (1, 20, True),
    "rules.manaSurge.regenScale": (1.0, 5.0, False),
    "rules.headwind.arrowSpeedScale": (0.3, 1.0, False),
    "rules.reinforce.perWave": (1, 5, True),
}
TOP_LEVEL_KEYS = {"_comment", "affixes", "eliteCoinBonus", "rules", "challenges"}
# Reinforcement elites cannot be bosses; the monster ids themselves live in campaign_schema.
MONSTER_FOR_REINFORCEMENT_EXCLUDED = "boss"


def describe():
    """What the planner needs to build its forms: ids, field names and limits, straight from this file."""
    return {
        "affixes": list(AFFIXES), "rules": list(RULES),
        "challenges": {kind: {"min": low, "max": high} for kind, (low, high) in CHALLENGE_LIMITS.items()},
        "fields": {"affixes": {key: list(value) for key, value in AFFIX_FIELDS.items()},
                   "rules": {key: list(value) for key, value in RULE_FIELDS.items()}},
        "limits": {path: {"min": low, "max": high, "integer": integer} for path, (low, high, integer) in LIMITS.items()},
        "reinforcementExcludes": MONSTER_FOR_REINFORCEMENT_EXCLUDED,
    }


def _number(value, minimum, maximum, integer):
    if integer:
        return type(value) is int and minimum <= value <= maximum
    return type(value) in (int, float) and math.isfinite(value) and minimum <= value <= maximum


def _text(entry, label):
    for key in ("name", "summary"):
        if not isinstance(entry.get(key), str) or not entry[key].strip():
            raise ValueError(f"{label} 的 {key} 不能为空")


def _exact(entry, keys, label):
    if not isinstance(entry, dict) or set(entry) != set(keys) | {"name", "summary"}:
        raise ValueError(f"{label} 的字段必须恰好是 {'、'.join(sorted(set(keys) | {'name', 'summary'}))}")
    _text(entry, label)


def validate_modifiers(data, monster_types):
    """Check modifiers.json. monster_types is the set of monster ids the game knows."""
    if not isinstance(data, dict) or set(data) - TOP_LEVEL_KEYS:
        raise ValueError("词缀与规则配置含有不认识的顶层字段")
    for section in ("affixes", "rules", "challenges"):
        if not isinstance(data.get(section), dict):
            raise ValueError(f"缺少 {section}")
    if set(data["affixes"]) != set(AFFIXES):
        raise ValueError("词缀必须恰好包含 " + "、".join(AFFIXES))
    if set(data["rules"]) != set(RULES):
        raise ValueError("战场规则必须恰好包含 " + "、".join(RULES))
    if set(data["challenges"]) != set(CHALLENGE_LIMITS):
        raise ValueError("挑战目标必须恰好包含 " + "、".join(CHALLENGE_LIMITS))

    def check_numbers(owner, path_prefix, fields):
        for field in fields:
            path = f"{path_prefix}.{field}"
            limit = LIMITS.get(path)
            if limit is None:
                continue
            if not _number(owner.get(field), *limit):
                raise ValueError(f"{path} 必须在 {limit[0]} 至 {limit[1]} 之间" + ("的整数" if limit[2] else ""))

    if not _number(data.get("eliteCoinBonus"), *LIMITS["eliteCoinBonus"]):
        raise ValueError("eliteCoinBonus 必须在 0 至 20 之间的整数")
    for affix, fields in AFFIX_FIELDS.items():
        entry = data["affixes"][affix]
        _exact(entry, fields, f"词缀 {affix}")
        check_numbers(entry, f"affixes.{affix}", fields)
    for rule, fields in RULE_FIELDS.items():
        entry = data["rules"][rule]
        _exact(entry, fields, f"规则 {rule}")
        check_numbers(entry, f"rules.{rule}", fields)
    monster = data["rules"]["reinforce"]["monster"]
    if monster not in monster_types or monster == MONSTER_FOR_REINFORCEMENT_EXCLUDED:
        raise ValueError("精英增援的怪物必须是已知的非 Boss 类型")
    for kind in CHALLENGE_LIMITS:
        _exact(data["challenges"][kind], (), f"挑战 {kind}")


def iter_groups(level):
    """Every spawn group of a level that is an object; shape errors are reported elsewhere."""
    waves = level.get("waves")
    for wave in waves if isinstance(waves, list) else []:
        groups = wave.get("groups") if isinstance(wave, dict) else None
        for group in groups if isinstance(groups, list) else []:
            if isinstance(group, dict):
                yield group


def group_size(group):
    """Monsters in a group: the length of a mixed group's list, else its count."""
    types = group.get("types")
    return len(types) if isinstance(types, list) else group.get("count")


def elite_indexes(group):
    """Spawn indexes that carry the affix. Mirrors EliteSpec::covers: the k-th elite lands at
    (k + 1) * size // (elites + 1), so a lone elite sits mid-group and several spread evenly."""
    elite, size = group.get("elite"), group_size(group)
    if not isinstance(elite, dict) or type(size) is not int or size < 1 or type(elite.get("count")) is not int:
        return set()
    elites = min(elite["count"], size)
    return {(k + 1) * size // (elites + 1) for k in range(elites)}


def validate_group_elite(group):
    """Check a group's optional elite spec against the same rules the game loader applies."""
    if "elite" not in group:
        return
    elite = group["elite"]
    if not isinstance(elite, dict) or set(elite) != {"affix", "count"}:
        raise ValueError("精英配置必须恰好包含 affix 和 count")
    if not isinstance(elite["affix"], str) or elite["affix"] not in AFFIXES:
        raise ValueError("未知的精英词缀")
    types = group.get("types")
    size = group_size(group)
    if type(size) is not int or size < 1:
        raise ValueError("带精英的出怪组必须有正整数数量")
    if type(elite["count"]) is not int or not 1 <= elite["count"] <= size:
        raise ValueError("精英数量必须在 1 至该组数量之间")
    members = types if isinstance(types, list) else [group.get("type")]
    if "boss" in members:
        raise ValueError("Boss 出怪组不能带精英词缀")


def validate_level_modifiers(level):
    """Check a level's optional battlefield rule and challenge, after its groups were checked."""
    if "rule" in level and (not isinstance(level["rule"], str) or level["rule"] not in RULES):
        raise ValueError("未知的战场规则")
    if "challenge" not in level:
        return
    challenge = level["challenge"]
    if not isinstance(challenge, dict) or not set(challenge) <= {"kind", "target"} or "kind" not in challenge:
        raise ValueError("挑战目标必须包含 kind，可含 target")
    kind = challenge["kind"]
    if not isinstance(kind, str) or kind not in CHALLENGE_LIMITS:
        raise ValueError("未知的挑战目标")
    low, high = CHALLENGE_LIMITS[kind]
    if "target" not in challenge:
        if low != high:
            raise ValueError("该挑战目标必须设置目标值")
        target = low
    else:
        target = challenge["target"]
        if type(target) is not int:
            raise ValueError("挑战目标值必须是整数")
    if not low <= target <= high:
        raise ValueError(f"挑战目标值必须在 {low} 至 {high} 之间")
    if kind == "commandFirst" and not any(
            isinstance(group.get("elite"), dict) and group["elite"].get("affix") == "command"
            for group in iter_groups(level)):
        raise ValueError("斩首号令需要本关至少有一组带号令词缀")

"""Validation for the 通关评级 stars: the global ratings.json and a level's optional ``rating`` override.

The game loads the same data in Source/Campaign/StarRating.* (strict loader, per-level override parser).
This file mirrors its limits and condition ids so the planner refuses what the game would refuse;
test_rating_schema.py reads that C++ header and fails if either side drifts.

Every level has three stars; each star is a list of conditions that must all hold. Star 1 is always
``clear``. A level may replace the conditions of star 2 or 3, or switch the star off. Earned stars are
permanent in the save, so editing a condition never revokes anything.
"""

from modifier_schema import iter_groups

STAR_COUNT = 3
NAME_LIMIT = 6
CONDITION_LIMIT = 4
# Condition ids in the order the game declares them. ``clear`` has no value; the rest take an integer.
CONDITIONS = ("clear", "wallAtLeast", "leaksAtMost", "bossVolleysAtMost")
VALUE_LIMITS = {
    "wallAtLeast": (1, 100),
    "leaksAtMost": (0, 99),
    "bossVolleysAtMost": (0, 9),
}
# A global default that needed a boss would be unattainable on every other level, so only a level
# that really has a boss group may use this one.
BOSS_ONLY = ("bossVolleysAtMost",)
OVERRIDABLE = (2, 3)
TOP_LEVEL_KEYS = {"_comment", "stars"}


def describe():
    """What the planner needs to build its forms, straight from this file."""
    return {
        "starCount": STAR_COUNT, "nameLimit": NAME_LIMIT, "conditionLimit": CONDITION_LIMIT,
        "conditions": list(CONDITIONS),
        "limits": {key: {"min": low, "max": high} for key, (low, high) in VALUE_LIMITS.items()},
        "bossOnly": list(BOSS_ONLY), "overridable": list(OVERRIDABLE),
    }


def level_has_boss(level):
    """True when a spawn group of the level is a boss group (same notion the elite check uses)."""
    for group in iter_groups(level):
        types = group.get("types")
        members = types if isinstance(types, list) else [group.get("type")]
        if "boss" in members:
            return True
    return False


def _name(value, label):
    if not isinstance(value, str):
        raise ValueError(f"{label}的名称必须是文字")
    if not 1 <= len(value) <= NAME_LIMIT:
        raise ValueError(f"{label}的名称须为 1 至 {NAME_LIMIT} 个字")
    if value[0] == " " or value[-1] == " ":
        raise ValueError(f"{label}的名称首尾不能有空格")
    if any(ord(character) < 0x20 or ord(character) == 0x7F for character in value):
        raise ValueError(f"{label}的名称不能含换行或控制字符")


def _condition(condition, label, allow_boss):
    """Check one condition object; returns its type."""
    if not isinstance(condition, dict):
        raise ValueError(f"{label}的条件格式无效")
    kind = condition.get("type")
    if not isinstance(kind, str) or kind not in CONDITIONS:
        raise ValueError(f"{label}含有未知的条件类型")
    if kind == "clear":
        if set(condition) != {"type"}:
            raise ValueError(f"{label}的通关条件不能带取值")
        return kind
    if set(condition) != {"type", "value"}:
        raise ValueError(f"{label}的 {kind} 必须恰好含有 type 和 value")
    low, high = VALUE_LIMITS[kind]
    value = condition["value"]
    if type(value) is not int or not low <= value <= high:
        raise ValueError(f"{label}的 {kind} 取值须是 {low} 至 {high} 的整数")
    if kind in BOSS_ONLY and not allow_boss:
        raise ValueError(f"{label}不能使用 {kind}，只有带首领的关卡可以在本关评级里用它")
    return kind


def _optional_conditions(conditions, label, allow_boss):
    """Stars 2 and 3: 1..CONDITION_LIMIT distinct conditions, none of them ``clear``."""
    if not isinstance(conditions, list):
        raise ValueError(f"{label}的条件必须是列表")
    if not 1 <= len(conditions) <= CONDITION_LIMIT:
        raise ValueError(f"{label}须有 1 至 {CONDITION_LIMIT} 条条件")
    seen = set()
    for condition in conditions:
        kind = _condition(condition, label, allow_boss)
        if kind == "clear":
            raise ValueError(f"{label}不能使用 clear，通关只属于第一颗星")
        if kind in seen:
            raise ValueError(f"{label}重复使用了条件 {kind}")
        seen.add(kind)


def validate_ratings(data):
    """Check ratings.json."""
    if not isinstance(data, dict) or "stars" not in data or set(data) - TOP_LEVEL_KEYS:
        raise ValueError("评级配置必须含有 stars，且不能有不认识的顶层字段")
    if "_comment" in data and not isinstance(data["_comment"], str):
        raise ValueError("_comment 必须是文字")
    stars = data["stars"]
    if not isinstance(stars, list) or len(stars) != STAR_COUNT:
        raise ValueError(f"评级必须恰好有 {STAR_COUNT} 颗星")
    for index, star in enumerate(stars, start=1):
        label = f"第 {index} 颗星"
        if not isinstance(star, dict) or set(star) != {"name", "conditions"}:
            raise ValueError(f"{label}必须恰好含有 name 和 conditions")
        _name(star["name"], label)
        if index == 1:
            if star["conditions"] != [{"type": "clear"}] or not isinstance(star["conditions"], list):
                raise ValueError("第 1 颗星的条件固定为通关")
        else:
            _optional_conditions(star["conditions"], label, allow_boss=False)


def validate_level_rating(level):
    """Check a level's optional ``rating`` override."""
    if "rating" not in level:
        return
    rating = level["rating"]
    if not isinstance(rating, dict):
        raise ValueError("本关评级必须是对象")
    allowed = {str(index) for index in OVERRIDABLE}
    if set(rating) - allowed:
        raise ValueError("本关评级只能改第 2、第 3 颗星，第 1 颗固定为通关")
    boss = level_has_boss(level)
    for key, entry in rating.items():
        label = f"本关第 {key} 颗星"
        if not isinstance(entry, dict):
            raise ValueError(f"{label}的评级必须是对象")
        if set(entry) == {"off"}:
            if entry["off"] is not True:
                raise ValueError(f"{label}的 off 只能是 true")
        elif set(entry) == {"conditions"}:
            _optional_conditions(entry["conditions"], label, allow_boss=boss)
        else:
            raise ValueError(f"{label}必须恰好是 {{\"off\": true}} 或 {{\"conditions\": [...]}}")

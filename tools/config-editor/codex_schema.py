"""Validation for the 守城手记 text and first-collection rewards stored in monsters.json.

The game loads the same data in Source/Battle/MonsterCodex.* (text limits, strict fields and the
built-in defaults). This file mirrors the limits so the planner refuses what the game would refuse;
test_codex_schema.py reads that C++ header and fails if either side drifts.

Every monster may carry a ``codex`` object. An old table without it stays valid and the game keeps
its built-in text; once written it must be complete and legal, or the game refuses the whole file.
"""

NAME_LIMIT = 10
LINE_LIMIT = 40
REWARD_LIMIT = 9999
TEXT_FIELDS = ("name", "tactic", "note")
REWARD_FIELDS = ("coins", "crystals")


def describe():
    """What the planner needs to build its forms, straight from this file."""
    return {"nameLimit": NAME_LIMIT, "lineLimit": LINE_LIMIT, "rewardLimit": REWARD_LIMIT,
            "textFields": list(TEXT_FIELDS), "rewardFields": list(REWARD_FIELDS)}


def _text(value, limit, label, monster_id):
    if not isinstance(value, str):
        raise ValueError(f"{monster_id} 的图鉴{label}必须是文字")
    if not 1 <= len(value) <= limit:  # Python counts characters, the game counts UTF-8 characters.
        raise ValueError(f"{monster_id} 的图鉴{label}须为 1 至 {limit} 个字")
    if value[0] == " " or value[-1] == " ":
        raise ValueError(f"{monster_id} 的图鉴{label}首尾不能有空格")
    if any(ord(character) < 0x20 or ord(character) == 0x7F for character in value):
        raise ValueError(f"{monster_id} 的图鉴{label}不能含换行或控制字符")


def _reward(value, label, monster_id):
    if not isinstance(value, int) or isinstance(value, bool) or not 0 <= value <= REWARD_LIMIT:
        raise ValueError(f"{monster_id} 的收录奖励{label}须是 0 至 {REWARD_LIMIT} 的整数")


def validate_codex(monsters):
    """Raise ValueError for the first codex entry the game would refuse."""
    for monster_id, attributes in monsters.items():
        if not isinstance(attributes, dict) or "codex" not in attributes:
            continue
        codex = attributes["codex"]
        if not isinstance(codex, dict):
            raise ValueError(f"{monster_id} 的图鉴配置格式无效")
        allowed = set(TEXT_FIELDS) | ({"reward"} if "reward" in codex else set())
        if set(codex) != allowed:
            raise ValueError(f"{monster_id} 的图鉴配置必须恰好含有 {', '.join(sorted(allowed))}")
        _text(codex["name"], NAME_LIMIT, "名称", monster_id)
        _text(codex["tactic"], LINE_LIMIT, "战法", monster_id)
        _text(codex["note"], LINE_LIMIT, "见闻", monster_id)
        if "reward" in codex:
            reward = codex["reward"]
            if not isinstance(reward, dict) or set(reward) != set(REWARD_FIELDS):
                raise ValueError(f"{monster_id} 的收录奖励必须恰好含有 coins、crystals")
            _reward(reward["coins"], "金币", monster_id)
            _reward(reward["crystals"], "水晶", monster_id)

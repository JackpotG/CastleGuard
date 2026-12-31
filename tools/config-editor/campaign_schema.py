"""Validation for the chapter and stable-level identity contract."""

import re
import math

from campaign_generator import normalize_generator
from modifier_schema import iter_groups, validate_group_elite, validate_level_modifiers
from rating_schema import validate_level_rating

MONSTER_TYPES = frozenset(("normal", "fast", "ranged", "buckler", "shield", "bomber", "flyer", "healer",
                           "splitter", "rager", "ghost", "summoner", "aegis", "boss"))
OVERRIDE_LIMITS = {
    "maxHp": (1, 99999, False), "speedMultiplier": (.1, 10, False),
    "bodyScale": (.25, 5, False), "actionPower": (0, 999, True),
    "actionInterval": (.05, 60, False), "attackRange": (0, 2000, False), "knockbackFactor": (0, 2, False),
    "coinDrop": (1, 100, True),
}


def validate_campaign(data):
    version = data.get("version", 1)
    if type(version) is not int or version not in (1, 2):
        raise ValueError("关卡配表版本必须为 1 或 2")
    levels = data.get("levels")
    if not isinstance(levels, list):
        raise ValueError("缺少关卡列表")
    for level in levels:
        if isinstance(level, dict) and "presence" in level and level["presence"] not in ("tutorial", "story", "boss"):
            raise ValueError("亲征类型必须是 tutorial、story 或 boss")
    if version == 1:
        return
    chapters = data.get("chapters")
    if not isinstance(chapters, list) or not chapters or not levels:
        raise ValueError("章节和关卡列表均不能为空")

    def check_id(entry, seen, kind):
        if not isinstance(entry, dict):
            raise ValueError(f"{kind}必须为对象")
        identity = entry.get("id")
        if not isinstance(identity, str) or not re.fullmatch(r"[A-Za-z0-9_-]{1,64}", identity):
            raise ValueError(f"{kind} ID 无效")
        if identity in seen:
            raise ValueError(f"{kind} ID 重复：{identity}")
        seen.add(identity)
        name = entry.get("name")
        if not isinstance(name, str) or not name.strip():
            raise ValueError(f"{kind}名称不能为空")

    chapter_ids = set()
    for chapter in chapters:
        check_id(chapter, chapter_ids, "章节")
        if "generator" in chapter:
            normalize_generator(chapter["generator"])
    level_ids = set()
    for level in levels:
        check_id(level, level_ids, "关卡")
        if not isinstance(level.get("chapter"), str) or level["chapter"] not in chapter_ids:
            raise ValueError("关卡所属章节不存在")
        if "locked" in level and type(level["locked"]) is not bool:
            raise ValueError("关卡锁定状态必须为布尔值")
        if "generated" in level:
            generated = level["generated"]
            if (not isinstance(generated, dict) or set(generated) != {"seed", "recipe", "stage"}
                    or type(generated["seed"]) is not int or not isinstance(generated["recipe"], str)
                    or type(generated["stage"]) is not int or generated["stage"] < 1):
                raise ValueError("关卡生成记录必须包含整数种子、配方名和关数")
        overrides = level.get("monsterOverrides", {})
        if not isinstance(overrides, dict):
            raise ValueError("关卡怪物独立配置必须为对象")
        for kind, fields in overrides.items():
            if kind not in MONSTER_TYPES or not isinstance(fields, dict):
                raise ValueError("无效的关卡怪物类型")
            for key, value in fields.items():
                limits = OVERRIDE_LIMITS.get(key)
                if not limits:
                    raise ValueError(f"不支持独立修改 {key}")
                low, high, integer = limits
                if type(value) not in (int, float) or not math.isfinite(value) or not low <= value <= high or (integer and type(value) is not int):
                    raise ValueError(f"{kind} 的 {key} 超出允许范围")
        reward = level.get("clearCrystals")
        if type(reward) is not int or not 0 <= reward <= 2147483647:
            raise ValueError("关卡通关水晶无效")
        waves = level.get("waves")
        if not isinstance(waves, list) or not waves:
            raise ValueError("关卡至少需要一波")
        for group in iter_groups(level):
            validate_group_elite(group)
        validate_level_modifiers(level)
        validate_level_rating(level)
